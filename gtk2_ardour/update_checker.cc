/*
 * Copyright (C) 2025 yu-di-feng
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program; if not, write to the Free Software Foundation, Inc.,
 * 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
 */

#include <string>
#include <thread>

#include <ytkmm/messagedialog.h>

#include "pbd/compose.h"
#include "pbd/openuri.h"

#include "ardour/revision.h"
#include "ardour_http.h"

#include "pbd/i18n.h"

#include "update_checker.h"

#define UPDATE_CHECK_URL "https://api.github.com/repos/yu-di-feng/ardour/releases/latest"

using namespace ArdourCurl;

using std::string;

/* extract a simple JSON "field": "value" string from an API response,
 * without pulling in a full JSON parser */
static string
json_string_field (const string& json, const char* field)
{
	const string key = string ("\"") + field + "\":";
	string::size_type p = json.find (key);
	if (p == string::npos) {
		return "";
	}
	p += key.size ();
	while (p < json.size () && (json[p] == ' ' || json[p] == '\t')) {
		++p;
	}
	if (p >= json.size () || json[p] != '"') {
		return "";
	}
	++p;
	string out;
	while (p < json.size () && json[p] != '"') {
		if (json[p] == '\\' && (p + 1) < json.size ()) {
			++p;
		}
		out += json[p];
		++p;
	}
	return out;
}

/* parse a version string into numeric components; accepts the local
 * git-describe form ("9.11-113-g88967d2a1b") as well as release tags
 * ("v9.11.111-zh") */
static bool
parse_version (string s, long v[3])
{
	if (!s.empty () && (s[0] == 'v' || s[0] == 'V')) {
		s = s.substr (1);
	}
	/* strip trailing commit hash of the describe form */
	const string::size_type ghash = s.rfind ("-g");
	if (ghash != string::npos
	    && s.find_first_not_of ("0123456789abcdef", ghash + 2) == string::npos
	    && s.size () > ghash + 2) {
		s = s.substr (0, ghash);
	}
	/* "9.11-113" or "9.11.111-zh" -> dot separated */
	for (size_t i = 0; i < s.size (); ++i) {
		if (s[i] == '-') {
			s[i] = '.';
		}
	}
	v[0] = v[1] = v[2] = 0;
	for (int i = 0; i < 3; ++i) {
		const string::size_type dot = s.find ('.');
		const string part = (dot == string::npos) ? s : s.substr (0, dot);
		if (part.empty () || part.find_first_not_of ("0123456789") != string::npos) {
			return false;
		}
		v[i] = atol (part.c_str ());
		if (dot == string::npos) {
			break;
		}
		s = s.substr (dot + 1);
	}
	return true;
}

static bool
is_newer_version (const string& remote, const string& local)
{
	long r[3], l[3];
	if (!parse_version (remote, r) || !parse_version (local, l)) {
		return false;
	}
	for (int i = 0; i < 3; ++i) {
		if (r[i] > l[i]) {
			return true;
		}
		if (r[i] < l[i]) {
			return false;
		}
	}
	return false;
}

/* GUI-thread helper: ask the user to download the new release */
static void
show_update_dialog (const string& version, const string& url)
{
	Gtk::MessageDialog dlg (
		string_compose (_("A new version of %1 (%2) is available."), PROGRAM_NAME, version),
		false, Gtk::MESSAGE_INFO, Gtk::BUTTONS_NONE);
	dlg.set_title (string_compose (_("%1: Update Available"), PROGRAM_NAME));
	dlg.set_secondary_text (_("Would you like to open the download page now?"), true);
	dlg.add_button (_("Download"), 100);
	dlg.add_button (_("Not Now"), Gtk::RESPONSE_CLOSE);
	if (dlg.run () == 100) {
		PBD::open_uri (url);
	}
}

void
UpdateChecker::check ()
{
	static bool checked = false;
	if (checked) {
		return;
	}
	checked = true;

	std::thread ([]() {
		HttpGet http;
		CURL* c = http.curl ();
		if (!c) {
			return;
		}
		curl_easy_setopt (c, CURLOPT_USERAGENT, PROGRAM_NAME "/" "update-check");
		curl_easy_setopt (c, CURLOPT_CONNECTTIMEOUT, 10L);
		curl_easy_setopt (c, CURLOPT_TIMEOUT, 20L);
		curl_easy_setopt (c, CURLOPT_FOLLOWLOCATION, 1L);

		const string json = http.get (UPDATE_CHECK_URL, false);
		if (json.empty ()) {
			return;
		}

		const string tag = json_string_field (json, "tag_name");
		const string url = json_string_field (json, "html_url");
		if (tag.empty () || url.empty ()) {
			return;
		}

		if (!is_newer_version (tag, ARDOUR::revision)) {
			return;
		}

		/* back to the GUI thread for the dialog */
		Glib::signal_idle ().connect_once ([tag, url]() {
			show_update_dialog (tag, url);
		});
	}).detach ();
}
