// by Marius Versteegen, 2026
// WebServer that lets go of a connection on which no request arrives.

#pragma once

#include <Arduino.h>
#include <WebServer.h>

namespace crt
{
	// The WebServer of Arduino handles one connection at a time. After accepting a connection it
	// waits up to HTTP_MAX_DATA_WAIT (5 s) for the request, and accepts nothing else meanwhile.
	// A browser opens connections it does not use at once: a spare one next to a slow one, or
	// the ones left over when the user clicks on to another page while a page is still loading.
	// Each of those held the server for 5 s. With a few in a row a file of the next page got no
	// connection at all (the browser gives up after about 21 s) and live measurements stood still.
	// Seen on the device (2026-11-14): leaving a page while it loads made a file of the next page
	// fail in about one of five tries.
	//
	// This class drops such a silent connection after SILENT_MS. A real request follows its
	// connection within milliseconds, also over WiFi, and is usually already waiting when the
	// connection is accepted. A browser that wants to use a dropped connection later notices that
	// it is closed and opens a new one.
	class SilentDropWebServer : public WebServer
	{
	public:
		static const uint32_t SILENT_MS = 300;

		using WebServer::WebServer;

		void handleClient() override
		{
			if (_currentStatus == HC_WAIT_READ && millis() - _statusChange > SILENT_MS &&
				_currentClient.connected() && !_currentClient.available())
			{
				// closed: WebServer::handleClient sees it is no longer connected, lets it go and
				// accepts the next connection on its next call
				_currentClient.stop();
				silentDrops++;
			}
			WebServer::handleClient();
		}

		// How many silent connections were dropped since the start (for /api/allmeasurements).
		uint32_t silentDrops = 0;
	};

} // end namespace crt
