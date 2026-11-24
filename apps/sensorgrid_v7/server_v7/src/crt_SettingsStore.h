// by Marius Versteegen, 2026
// General settings of server_v7 (page Algemene Instellingen, for an Admin), stored in NVS.

#pragma once
#include <Arduino.h>
#include <Preferences.h>

namespace crt
{
	// Stored in NVS (namespace "settings"), like the accounts: independent of the SD card, so the
	// settings belong to the measuring system and not to the card that happens to be in it.
	//
	// For now there is one setting:
	//   sameGridLc  bool  true:  all sensor grids are calibrated with the same loadcell (one modified
	//                            3D printer with its loadcell, one sensor grid at a time)
	//                     false: each sensor grid can have been calibrated with another loadcell
	//                            (several modified printers, each with its own loadcell)
	//                     Absent = false, which is how the website worked before this setting existed.
	// The page Grid Kalibreren follows it (gridcalfiles.js): with true, a Calibrate of the loadcell
	// of one sensor is taken over for the other sensors, and the page warns when more than one
	// sensor is connected.
	class SettingsStore
	{
	private:
		static constexpr const char* NVS_NAMESPACE = "settings";
		static constexpr const char* KEY_SAME_GRID_LC = "sameGridLc";

		Preferences prefs;
		bool sameGridLc;

	public:
		SettingsStore() : sameGridLc(false)
		{
		}

		void begin()
		{
			prefs.begin(NVS_NAMESPACE, false);
			sameGridLc = prefs.isKey(KEY_SAME_GRID_LC) ? prefs.getBool(KEY_SAME_GRID_LC, false) : false;
			ESP_LOGI("SettingsStore", "sensor grids calibrated with %s", sameGridLc ? "the same loadcell" : "a loadcell of their own");
		}

		bool sameGridLoadcell() const { return sameGridLc; }

		// false when it could not be written to flash; the setting then stays as it was.
		bool setSameGridLoadcell(bool value)
		{
			if (prefs.putBool(KEY_SAME_GRID_LC, value) != 1) return false;
			sameGridLc = value;
			return true;
		}
	};

} // end namespace crt
