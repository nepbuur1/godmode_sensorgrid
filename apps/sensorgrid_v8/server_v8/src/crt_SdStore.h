// by Marius Versteegen, 2026
// Recordings and snapshots on the microSD card of the server, plus the HTTP API the Grid page
// uses for its Opslaan and Laden buttons.

#pragma once
#include <Arduino.h>
#include <WebServer.h>
#include <uri/UriBraces.h>
#include <dirent.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <crt_ISdCard.h>      // libs/SdCard: the card, whatever board it is on (chosen in crt_ServerNode.h)
#include <crt_SdCardFiles.h>  // readFully: files are read with open/read, not fopen/fread (see there why)
#include "crt_AccountWeb.h"
#include "crt_LazyImg.h"

namespace crt
{
	// Folders on the card:
	//   kalibraties/            recording_kalibratie_<stamp>_org.json
	//   patientmetingen/<id>/   recording_<id>_<stamp>_org.json, snapshots_<id>_<stamp>_org.json
	//   snapshots_andere/       snapshots_andere_<stamp>_org.json (snapshots that are no patient measurement)
	//   current_state/          the current calibration: sensorgridKalibratie.json, and the calibration
	//                           of the loadcells in two files: loadcellen_voor_gridKalibratie.json (the
	//                           loadcells used to calibrate the sensor grids, page Grid Kalibreren) and
	//                           loadcellen_voor_patientMeting.json (the loadcells used when a patient is
	//                           measured, page Patient Meten). loadCellKalibratie.json is the single file
	//                           from before 2026-11-15; the website reads it while one of the two new
	//                           files is not there yet. These files are replaced on every save; the
	//                           previous version stays next to it as <name>.bak.
	// <id> may start with the test prefix "zzz-" ("-", so "_" only ever separates the name fields).
	// <stamp> is YYYY-MM-DDTHH-MM-SS. A recording or snapshot file is written once and never replaced:
	// a name that already exists is refused, so all of them on the card are originals (_org).
	//
	// API (all calls need a login; a Gebruiker can list and read patientmetingen only, and
	// current_state is for an Admin only):
	//   GET  /api/sd/status                     {"ok":true,"mounted":bool}
	//   GET  /api/sd/list?dir=<folder>          {"ok":true,"files":[{"name":..,"size":..}]}
	//   GET  /api/sd/file?path=<folder>/<name>  the file itself
	//   POST /api/sd/save?path=<folder>/<name>  multipart/form-data with the file; streamed to
	//                                           <name>.tmp and renamed when complete, so a power
	//                                           cut never leaves a half file under the real name
	class SdStore
	{
	private:
		static const unsigned long REMOUNT_INTERVAL_MS = 5000;
		static const size_t IO_BUFFER_SIZE = 4096;
		static const size_t MAX_ID_LENGTH = 40;

		enum class Folder : uint8_t { Invalid, Kalibraties, SnapshotsAndere, Patient, CurrentState };

		WebServer& server;
		AccountWeb& accounts;
		ISdCard& card;
		unsigned long lastMountTryMs;
		bool mountTried;

		// State of the upload in progress (the WebServer handles one request at a time).
		FILE* saveFile;
		String saveTmpPath;
		String saveFinalPath;
		int saveStatus;          // 0 = fine so far, otherwise the HTTP error code
		String saveError;
		bool saveSeen;           // the request contained a file part
		bool saveReplace;        // current_state: an existing file is replaced (and kept as .bak)

		// --- names ---

		static bool isLowerAlnum(char c)
		{
			return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
		}

		// Optional test prefix "zzz-", then 1..40 lowercase letters and digits.
		// "kalibratie" and "andere" are reserved for the file names of the other folders.
		static bool isValidPatientId(const String& id)
		{
			int start = id.startsWith("zzz-") ? 4 : 0;
			int len = id.length() - start;
			if (len < 1 || len > (int)MAX_ID_LENGTH) return false;
			for (int i = start; i < (int)id.length(); i++)
			{
				if (!isLowerAlnum(id[i])) return false;
			}
			return id != "kalibratie" && id != "andere";
		}

		// YYYY-MM-DDTHH-MM-SS
		static bool isStamp(const String& s)
		{
			static const char* PATTERN = "dddd-dd-ddTdd-dd-dd";
			if (s.length() != 19) return false;
			for (int i = 0; i < 19; i++)
			{
				char p = PATTERN[i];
				if (p == 'd' ? !isDigit(s[i]) : s[i] != p) return false;
			}
			return true;
		}

		// "kalibraties", "snapshots_andere" or "patientmetingen/<id>". part receives what the file
		// names in that folder contain after "recording_" / "snapshots_".
		static Folder parseFolder(const String& dir, String& part)
		{
			if (dir == "kalibraties") { part = "kalibratie"; return Folder::Kalibraties; }
			if (dir == "snapshots_andere") { part = "andere"; return Folder::SnapshotsAndere; }
			if (dir == "current_state") { part = ""; return Folder::CurrentState; }
			static const char* PATIENT = "patientmetingen/";
			if (dir.startsWith(PATIENT))
			{
				part = dir.substring(strlen(PATIENT));
				if (isValidPatientId(part)) return Folder::Patient;
			}
			return Folder::Invalid;
		}

		// The files of current_state: fixed names.
		static bool isCurrentStateName(const String& name)
		{
			return name == "sensorgridKalibratie.json" ||
				name == "loadcellen_voor_gridKalibratie.json" || name == "loadcellen_voor_patientMeting.json" ||
				name == "loadCellKalibratie.json";   // the single loadcell file from before 2026-11-15
		}

		// A name that may be written into the folder: <word>_<part>_<stamp>_org.json, where
		// kalibraties only holds recordings and snapshots_andere only snapshots.
		static bool isWritableName(Folder folder, const String& part, const String& name)
		{
			if (folder == Folder::CurrentState) return isCurrentStateName(name);
			static const char* TAIL = "_org.json";
			String rest;
			if (name.startsWith("recording_") && folder != Folder::SnapshotsAndere) rest = name.substring(10);
			else if (name.startsWith("snapshots_") && folder != Folder::Kalibraties) rest = name.substring(10);
			else return false;
			if (!rest.endsWith(TAIL)) return false;
			rest = rest.substring(0, rest.length() - strlen(TAIL));
			if (rest.length() < 21) return false;
			String stamp = rest.substring(rest.length() - 19);
			return isStamp(stamp) && rest[rest.length() - 20] == '_' && rest.substring(0, rest.length() - 20) == part;
		}

		// Any .json file that is safe to read and to put in a JSON list unescaped.
		static bool isReadableName(const String& name)
		{
			if (name.length() < 6 || name[0] == '.' || !name.endsWith(".json")) return false;
			for (int i = 0; i < (int)name.length(); i++)
			{
				char c = name[i];
				if (!isAlphaNumeric(c) && c != '_' && c != '-' && c != '.') return false;
			}
			return true;
		}

		static void splitPath(const String& path, String& dir, String& name)
		{
			int slash = path.lastIndexOf('/');
			dir = (slash < 0) ? "" : path.substring(0, slash);
			name = (slash < 0) ? path : path.substring(slash + 1);
		}

		static String fullPath(const String& rel)
		{
			return String(ISdCard::MOUNT_POINT) + "/" + rel;
		}

		// --- card ---

		void createFolders()
		{
			static const char* FOLDERS[] = { "current_state", "kalibraties", "patientmetingen", "snapshots_andere" };
			for (const char* f : FOLDERS)
			{
				mkdir(fullPath(f).c_str(), 0775);   // an existing folder is fine
			}
		}

		// Is there a card that can be used right now? Every handler asks this before it touches a file.
		//  - Mounted: the card is asked whether it still answers (ISdCard::isResponding). A card
		//    that was taken out and put back (to copy new manuals onto it, say) does not: then
		//    it is unmounted and mounted again at once, so the swap needs no restart of the
		//    server, and what FAT remembered of the card as it was is dropped.
		//  - Not mounted: retries now and then, so a card inserted later is found too.
		// No file is open at this point: the WebServer handles one request at a time, and a save
		// asks this before it opens its file.
		bool ensureMounted()
		{
			if (card.isMounted())
			{
				if (card.isResponding()) return true;
				ESP_LOGW("SdStore", "SD card does not answer any more (taken out?): mounting again");
				card.unmount();
				mountTried = false;   // look for a card at once, not after the interval
			}
			if (mountTried && millis() - lastMountTryMs < REMOUNT_INTERVAL_MS) return false;
			mountTried = true;
			lastMountTryMs = millis();
			if (!card.mount()) return false;
			createFolders();
			ISdCard::Properties p = card.getProperties();
			ESP_LOGI("SdStore", "SD card %.8s mounted, %llu MB (%s, %d kHz)", p.name,
				p.capacityBytes / (1024ULL * 1024ULL), card.getDriverName(), p.busFreqKhz);
			return true;
		}

		// --- responses ---

		void sendError(int code, const String& msg)
		{
			server.send(code, "application/json", "{\"ok\":false,\"error\":\"" + msg + "\"}");
		}

		// May this role use the folder? current_state: every role reads it (the pages Patient Meten
		// and Kalibreren load the calibration from it when they open); an Admin writes it, and an
		// Onderzoeker too (Herkalibreer druksensoren saves the calibration). A Gebruiker reads
		// patientmetingen only (and may write the measurement folders).
		static bool roleAllowed(int role, Folder folder, bool forWriting)
		{
			if (folder == Folder::CurrentState) return !forWriting || role >= (int)Role::Onderzoeker;
			return forWriting || role != (int)Role::Gebruiker || folder == Folder::Patient;
		}

		// Logged in, card present and the folder allowed for this role? Otherwise answers.
		bool checkAccess(Folder folder, bool forWriting)
		{
			int role = accounts.currentRole();
			if (role < 0) { sendError(401, "Niet ingelogd."); return false; }
			if (folder == Folder::Invalid) { sendError(400, "Ongeldige map of bestandsnaam."); return false; }
			if (!roleAllowed(role, folder, forWriting))
			{
				sendError(403, "Geen toegang tot deze map.");
				return false;
			}
			if (!ensureMounted()) { sendError(503, "Geen SD-kaart gevonden."); return false; }
			return true;
		}

		// --- handlers ---

		void handleStatus()
		{
			if (accounts.currentRole() < 0) { sendError(401, "Niet ingelogd."); return; }
			server.send(200, "application/json",
				String("{\"ok\":true,\"mounted\":") + (ensureMounted() ? "true" : "false") + "}");
		}

		void handleList()
		{
			String dir = server.arg("dir");
			String part;
			Folder folder = parseFolder(dir, part);
			if (!checkAccess(folder, false)) return;

			String json = "{\"ok\":true,\"files\":[";
			DIR* d = opendir(fullPath(dir).c_str());
			if (d != nullptr)   // a patient without files yet has no folder: an empty list
			{
				bool first = true;
				struct dirent* e;
				while ((e = readdir(d)) != nullptr)
				{
					String name = e->d_name;
					if (e->d_type == DT_DIR || !isReadableName(name)) continue;
					struct stat st;
					long size = (stat(fullPath(dir + "/" + name).c_str(), &st) == 0) ? (long)st.st_size : 0;
					json += String(first ? "" : ",") + "{\"name\":\"" + name + "\",\"size\":" + String(size) + "}";
					first = false;
				}
				closedir(d);
			}
			json += "]}";
			server.send(200, "application/json", json);
		}

		void handleFile()
		{
			String dir, name, part;
			splitPath(server.arg("path"), dir, name);
			Folder folder = parseFolder(dir, part);
			if (!isReadableName(name)) folder = Folder::Invalid;
			if (folder == Folder::CurrentState && !isCurrentStateName(name)) folder = Folder::Invalid;
			if (!checkAccess(folder, false)) return;

			String path = fullPath(dir + "/" + name);
			struct stat st;
			// current_state: a power cut during a save can leave only the previous version (.bak)
			if (folder == Folder::CurrentState && stat(path.c_str(), &st) != 0) path += ".bak";
			int fd = (stat(path.c_str(), &st) == 0) ? ::open(path.c_str(), O_RDONLY) : -1;
			if (fd < 0) { sendError(404, "Bestand niet gevonden."); return; }

			uint8_t* buf = (uint8_t*)malloc(IO_BUFFER_SIZE);
			if (buf == nullptr) { ::close(fd); sendError(500, "Te weinig geheugen."); return; }
			server.setContentLength(st.st_size);
			server.sendHeader("Cache-Control", "no-store");
			server.send(200, "application/json", "");
			size_t n;
			while ((n = SdCardFiles::readFully(fd, buf, IO_BUFFER_SIZE)) > 0)
			{
				server.sendContent((const char*)buf, n);
			}
			free(buf);
			::close(fd);
		}

		// --- the user manual and the quickstart guide, read from the card ---
		//
		// The last two links of the navigation bar, "Quickstart Guide" and "User Manual", open
		// /quickstart/ and /manual/ in a new tab. These documents are not part of the firmware: they
		// are on the card, so the text can change without flashing:
		//   Manuals/UserManual_gebruiker/UserManual_gebruiker.html            and its folder img/
		//   Manuals/UserManual_onderzoeker/UserManual_onderzoeker.html        and its folder img/
		//   Manuals/QuickstartGuide_gebruiker/QuickstartGuide_gebruiker.html      and its folder img/
		//   Manuals/QuickstartGuide_onderzoeker/QuickstartGuide_onderzoeker.html  and its folder img/
		// These are copies of the four folders of apps/sensorgrid_v8/docs (the .html is exported
		// from the .md), put there with the card in a pc.
		// Which one is shown follows from the role of the login: a Gebruiker gets the gebruiker
		// version, an Onderzoeker and an Admin the onderzoeker version. There is no way to ask for
		// the other one.
		// A page refers to its images as img/<name>, which the browser asks as /manual/img/<name>
		// or /quickstart/img/<name>.
		//  - The HTML is sent with loading="lazy" added to every image (crt_LazyImg.h), so the
		//    browser fetches an image when it comes near the screen instead of all at once: the
		//    server handles one connection at a time and would be busy for seconds otherwise.
		//  - An image carries an ETag (size and time of the file). The browser keeps the image and
		//    asks whether it is still the same one (304 without the image); after a new copy on the
		//    card it gets the new image.
		//  - The documents link to each other the way that works on a pc and on the card: by file,
		//    ../UserManual_gebruiker/UserManual_gebruiker.html#anchor. From /quickstart/ the browser
		//    asks that as /UserManual_gebruiker/UserManual_gebruiker.html; the server answers such an
		//    address with a redirect to /manual/ (or /quickstart/), and the browser keeps the #anchor.
		static constexpr const char* MANUAL_DIR = "Manuals";
		static const size_t MANUAL_NAME_MAX = 64;

		enum class DocKind { Manual = 0, Quickstart = 1 };
		static const int DOC_KINDS = 2;

		struct DocInfo
		{
			const char* url;          // where the website shows it (with the slash at the end)
			const char* title;
			const char* missing;      // the first line of the page that says it is not on the card
			const char* gebruiker;    // folder and file name for a Gebruiker
			const char* onderzoeker;  // folder and file name for an Onderzoeker and an Admin
		};

		static const DocInfo& docInfo(DocKind kind)
		{
			static const DocInfo docs[DOC_KINDS] = {
				{ "/manual/", "User Manual", "De handleiding kan niet worden getoond.",
					"UserManual_gebruiker", "UserManual_onderzoeker" },
				{ "/quickstart/", "Quickstart Guide", "De Quickstart Guide kan niet worden getoond.",
					"QuickstartGuide_gebruiker", "QuickstartGuide_onderzoeker" },
			};
			return docs[(int)kind];
		}

		static const char* docName(DocKind kind, int role)
		{
			const DocInfo& d = docInfo(kind);
			return role == (int)Role::Gebruiker ? d.gebruiker : d.onderzoeker;
		}

		// The media type of an image of a document, or nullptr when the name is not one: letters,
		// digits, _ - and . only (so no folder and no ..), with a known extension.
		static const char* manualImageType(const String& file)
		{
			if (file.length() == 0 || file.length() > MANUAL_NAME_MAX || file.indexOf("..") >= 0) return nullptr;
			for (size_t i = 0; i < file.length(); i++)
			{
				char c = file[i];
				bool okChar = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
					c == '_' || c == '-' || c == '.';
				if (!okChar) return nullptr;
			}
			String lower = file;
			lower.toLowerCase();
			if (lower.endsWith(".png")) return "image/png";
			if (lower.endsWith(".jpg") || lower.endsWith(".jpeg")) return "image/jpeg";
			if (lower.endsWith(".gif")) return "image/gif";
			if (lower.endsWith(".webp")) return "image/webp";
			if (lower.endsWith(".svg")) return "image/svg+xml";
			return nullptr;
		}

		static void manualSink(const char* data, size_t len, void* ctx)
		{
			((WebServer*)ctx)->sendContent(data, len);
		}

		// The document is not there: say what was looked for, in the page itself.
		void sendManualMissing(DocKind kind, const String& why, const String& rel)
		{
			const DocInfo& d = docInfo(kind);
			String html = F("<!doctype html><html lang=\"nl\"><head><meta charset=\"utf-8\"><title>");
			html += d.title;
			html += F("</title><meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">"
				"<style>body{font-family:system-ui,sans-serif;background:#fafafa;color:#222;max-width:40rem;"
				"margin:3rem auto;padding:1rem}code{background:#eee;padding:.1rem .3rem}</style></head><body><h1>");
			html += d.title;
			html += F("</h1><p>");
			html += d.missing;
			html += F("</p><p>");
			html += why;
			html += F("</p><p>Gezocht op de SD-kaart: <code>");
			html += rel;
			html += F("</code></p><p>De handleidingen staan op de SD-kaart in de map <code>Manuals</code>, elk in een eigen map "
				"met het .html-bestand en de map <code>img</code>: <code>UserManual_gebruiker</code>, "
				"<code>UserManual_onderzoeker</code>, <code>QuickstartGuide_gebruiker</code> en "
				"<code>QuickstartGuide_onderzoeker</code>. Vraag een Admin of de ontwikkelaars om ze erop te zetten.</p></body></html>");
			server.sendHeader("Cache-Control", "no-store");
			server.send(404, "text/html", html);
		}

		void handleManualPage(DocKind kind)
		{
			int role = accounts.currentRole();
			if (role < 0)
			{
				server.sendHeader("Location", "/login");
				server.send(302, "text/plain", "");
				return;
			}
			String name = docName(kind, role);
			String rel = String(MANUAL_DIR) + "/" + name + "/" + name + ".html";
			if (!ensureMounted()) { sendManualMissing(kind, "Geen SD-kaart gevonden.", rel); return; }
			int fd = ::open(fullPath(rel).c_str(), O_RDONLY);
			if (fd < 0) { sendManualMissing(kind, "Het bestand staat niet op de SD-kaart.", rel); return; }
			char* buf = (char*)malloc(IO_BUFFER_SIZE);
			if (buf == nullptr) { ::close(fd); server.send(500, "text/plain", "Te weinig geheugen."); return; }

			// the length is not known in advance (the filter adds text): sent in chunks
			server.setContentLength(CONTENT_LENGTH_UNKNOWN);
			server.sendHeader("Cache-Control", "no-store");
			server.send(200, "text/html", "");
			LazyImgFilter filter(manualSink, &server);
			size_t n;
			while ((n = SdCardFiles::readFully(fd, (uint8_t*)buf, IO_BUFFER_SIZE)) > 0)
			{
				filter.feed(buf, n);
			}
			server.sendContent("");   // ends the chunked answer
			free(buf);
			::close(fd);
		}

		void handleManualImage(DocKind kind, const String& file)
		{
			int role = accounts.currentRole();
			if (role < 0) { server.send(401, "text/plain", "Niet ingelogd."); return; }
			const char* type = manualImageType(file);
			if (type == nullptr) { server.send(404, "text/plain", "Niet gevonden."); return; }
			if (!ensureMounted()) { server.send(503, "text/plain", "Geen SD-kaart gevonden."); return; }
			String path = fullPath(String(MANUAL_DIR) + "/" + docName(kind, role) + "/img/" + file);
			struct stat st;
			int fd = (stat(path.c_str(), &st) == 0) ? ::open(path.c_str(), O_RDONLY) : -1;
			if (fd < 0) { server.send(404, "text/plain", "Niet gevonden."); return; }

			String etag = String("\"") + String((unsigned long)st.st_size) + "-" + String((unsigned long)st.st_mtime) + "\"";
			server.sendHeader("ETag", etag);
			server.sendHeader("Cache-Control", "no-cache");   // keep it, but ask whether it is still the same
			if (server.header("If-None-Match") == etag)
			{
				::close(fd);
				server.send(304, type, "");
				return;
			}
			uint8_t* buf = (uint8_t*)malloc(IO_BUFFER_SIZE);
			if (buf == nullptr) { ::close(fd); server.send(500, "text/plain", "Te weinig geheugen."); return; }
			server.setContentLength(st.st_size);
			server.send(200, type, "");
			size_t n;
			while ((n = SdCardFiles::readFully(fd, buf, IO_BUFFER_SIZE)) > 0)
			{
				server.sendContent((const char*)buf, n);
			}
			free(buf);
			::close(fd);
		}

		void redirectTo(const char* url)
		{
			server.sendHeader("Location", url);
			server.send(302, "text/plain", "");
		}

		// The addresses of one document: /manual -> /manual/ (with the slash, so that img/<name> in
		// the page becomes /manual/img/<name>), the page, its images, and the two file names other
		// documents link to.
		void addDocRoutes(DocKind kind)
		{
			const DocInfo& d = docInfo(kind);
			String withSlash = d.url;                                          // "/manual/"
			String bare = withSlash.substring(0, withSlash.length() - 1);      // "/manual"
			server.on(bare, HTTP_GET, [this, kind]() { redirectTo(docInfo(kind).url); });
			server.on(withSlash, HTTP_GET, [this, kind]() { handleManualPage(kind); });
			server.on(UriBraces(withSlash + "img/{}"), HTTP_GET, [this, kind]() { handleManualImage(kind, server.pathArg(0)); });
			for (const char* name : { d.gebruiker, d.onderzoeker })
			{
				server.on(String("/") + name + "/" + name + ".html", HTTP_GET, [this, kind]() { redirectTo(docInfo(kind).url); });
			}
		}

		void failSave(int code, const String& msg)
		{
			if (saveFile != nullptr)
			{
				fclose(saveFile);
				saveFile = nullptr;
				remove(saveTmpPath.c_str());
			}
			if (saveStatus == 0)
			{
				saveStatus = code;
				saveError = msg;
			}
		}

		// Called for every piece of the uploaded file.
		void handleSaveUpload()
		{
			HTTPUpload& up = server.upload();
			if (up.status == UPLOAD_FILE_START)
			{
				saveSeen = true;
				saveStatus = 0;
				saveError = "";
				saveFile = nullptr;

				String dir, name, part;
				splitPath(server.arg("path"), dir, name);
				Folder folder = parseFolder(dir, part);
				int role = accounts.currentRole();
				if (role < 0) { failSave(401, "Niet ingelogd."); return; }
				if (folder == Folder::Invalid || !isWritableName(folder, part, name))
				{
					failSave(400, "Ongeldige map of bestandsnaam.");
					return;
				}
				if (!roleAllowed(role, folder, true)) { failSave(403, "Geen toegang tot deze map."); return; }
				if (!ensureMounted()) { failSave(503, "Geen SD-kaart gevonden."); return; }

				if (folder == Folder::Patient) mkdir(fullPath(dir).c_str(), 0775);
				saveFinalPath = fullPath(dir + "/" + name);
				saveTmpPath = saveFinalPath + ".tmp";
				saveReplace = (folder == Folder::CurrentState);
				struct stat st;
				if (!saveReplace && stat(saveFinalPath.c_str(), &st) == 0)
				{
					failSave(409, "Dit bestand staat al op de SD-kaart; opnieuw opslaan wordt niet ondersteund.");
					return;
				}
				remove(saveTmpPath.c_str());   // left over from an interrupted earlier attempt
				saveFile = fopen(saveTmpPath.c_str(), "wb");
				if (saveFile == nullptr) { failSave(500, "Kan niet schrijven op de SD-kaart."); return; }
				setvbuf(saveFile, nullptr, _IOFBF, IO_BUFFER_SIZE);
			}
			else if (up.status == UPLOAD_FILE_WRITE)
			{
				if (saveFile != nullptr && fwrite(up.buf, 1, up.currentSize, saveFile) != up.currentSize)
				{
					failSave(500, "Schrijven op de SD-kaart mislukt (kaart vol?).");
				}
			}
			else if (up.status == UPLOAD_FILE_END)
			{
				if (saveFile == nullptr) return;
				bool closed = (fclose(saveFile) == 0);
				saveFile = nullptr;
				if (!closed) { remove(saveTmpPath.c_str()); failSave(500, "Schrijven op de SD-kaart mislukt."); return; }
				if (saveReplace)
				{
					// FAT cannot rename onto an existing file: the current version becomes .bak first
					// (and stays there as the previous version).
					String bak = saveFinalPath + ".bak";
					struct stat st;
					if (stat(saveFinalPath.c_str(), &st) == 0)
					{
						remove(bak.c_str());
						rename(saveFinalPath.c_str(), bak.c_str());
					}
					if (rename(saveTmpPath.c_str(), saveFinalPath.c_str()) != 0)
					{
						rename(bak.c_str(), saveFinalPath.c_str());
						remove(saveTmpPath.c_str());
						failSave(500, "Schrijven op de SD-kaart mislukt.");
						return;
					}
				}
				else if (rename(saveTmpPath.c_str(), saveFinalPath.c_str()) != 0)
				{
					remove(saveTmpPath.c_str());
					failSave(409, "Dit bestand staat al op de SD-kaart; opnieuw opslaan wordt niet ondersteund.");
					return;
				}
				ESP_LOGI("SdStore", "Saved %s (%u bytes)", saveFinalPath.c_str(), (unsigned)up.totalSize);
			}
			else if (up.status == UPLOAD_FILE_ABORTED)
			{
				failSave(500, "Opslaan afgebroken.");
			}
		}

		// Called once the whole request has been received.
		void handleSaveDone()
		{
			if (!saveSeen) sendError(400, "Geen bestand ontvangen.");
			else if (saveStatus != 0) sendError(saveStatus, saveError);
			else server.send(200, "application/json", "{\"ok\":true}");
			saveSeen = false;
		}

	public:
		SdStore(WebServer& webServer, AccountWeb& accountWeb, ISdCard& sdCard)
			: server(webServer), accounts(accountWeb), card(sdCard),
			  lastMountTryMs(0), mountTried(false),
			  saveFile(nullptr), saveStatus(0), saveSeen(false), saveReplace(false)
		{
		}

		// Call before server.begin(). A missing card is not fatal: the API then answers 503
		// and the card is looked for again on later requests.
		void begin()
		{
			if (!ensureMounted()) ESP_LOGW("SdStore", "No SD card: Opslaan/Laden unavailable until one is inserted");

			server.on("/api/sd/status", HTTP_GET, [this]() { handleStatus(); });
			server.on("/api/sd/list", HTTP_GET, [this]() { handleList(); });
			server.on("/api/sd/file", HTTP_GET, [this]() { handleFile(); });
			server.on("/api/sd/save", HTTP_POST, [this]() { handleSaveDone(); }, [this]() { handleSaveUpload(); });
			// the user manual and the quickstart guide (see handleManualPage)
			addDocRoutes(DocKind::Manual);
			addDocRoutes(DocKind::Quickstart);
		}
	};

} // end namespace crt
