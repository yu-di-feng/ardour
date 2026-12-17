/*
 * 本 fork 的更新检查实现。
 * 状态文件记录最近一次成功检查的时间与最近提示过的版本号，
 * 24 小时内不重复请求；查询失败静默。
 */

#include <cstdlib>
#include <ctime>
#include <fstream>
#include <string>

#include <glibmm/main.h>
#include <glibmm/thread.h>
#include <ytkmm/label.h>

#include "pbd/compose.h"
#include "pbd/i18n.h"
#include "pbd/openuri.h"

#include "ardour/filesystem_paths.h"

#include "ardour_dialog.h"
#include "ardour_http.h"
#include "fork_update_check.h"

using std::string;

static const char* FORK_RELEASES_API   = "https://api.github.com/repos/yu-di-feng/ardour/releases/latest";
static const char* FORK_STATE_FILE     = "last_seen_release";
static const long  FORK_CHECK_INTERVAL = 86400; /* 秒 */

ForkUpdateCheck&
ForkUpdateCheck::instance ()
{
	static ForkUpdateCheck fuc;
	return fuc;
}

ForkUpdateCheck::ForkUpdateCheck ()
	: _update_available (false)
{
	_dispatcher.connect (sigc::mem_fun (*this, &ForkUpdateCheck::on_result));
}

void
ForkUpdateCheck::schedule ()
{
	Glib::signal_timeout ().connect_seconds_once (
		sigc::mem_fun (*this, &ForkUpdateCheck::start_check), 30);
}

static string
state_file_path ()
{
	return Glib::build_filename (ARDOUR::user_config_directory (), FORK_STATE_FILE);
}

static bool
read_state (string& seen_tag, long& last_check)
{
	std::ifstream f (state_file_path ().c_str ());
	if (!f) {
		return false;
	}
	string k, v;
	while (f >> k >> v) {
		if (k == "tag") {
			seen_tag = v;
		} else if (k == "check") {
			last_check = atol (v.c_str ());
		}
	}
	return true;
}

static void
write_state (const string& seen_tag, long last_check)
{
	std::ofstream f (state_file_path ().c_str ());
	if (!f) {
		return;
	}
	f << "check " << last_check << "\n";
	f << "tag " << seen_tag << "\n";
}

/* 在 JSON 中提取 "key":"value"（足够应对 GitHub Releases 响应） */
static bool
extract_json_string (const string& json, const string& key, string& value)
{
	const string needle = "\"" + key + "\":";
	string::size_type p = json.find (needle);
	if (p == string::npos) {
		return false;
	}
	p += needle.size ();
	while (p < json.size () && (json[p] == ' ' || json[p] == '\t')) {
		++p;
	}
	if (p >= json.size () || json[p] != '"') {
		return false;
	}
	++p;
	string out;
	while (p < json.size () && json[p] != '"') {
		if (json[p] == '\\' && p + 1 < json.size ()) {
			++p;
		}
		out += json[p];
		++p;
	}
	value = out;
	return true;
}

void
ForkUpdateCheck::start_check ()
{
	/* 节流：24h 内不重复请求 */
	string seen_tag;
	long last_check = 0;
	read_state (seen_tag, last_check);
	const long now = (long) time (NULL);
	if (last_check > 0 && now - last_check < FORK_CHECK_INTERVAL) {
		return;
	}

	_update_available = false;
	_latest_tag.clear ();
	_latest_url.clear ();

	Glib::Thread::create (sigc::mem_fun (*this, &ForkUpdateCheck::check_in_background), false);
}

void
ForkUpdateCheck::check_in_background ()
{
	const string json = ArdourCurl::http_get (FORK_RELEASES_API, false);
	if (json.empty ()) {
		return; /* 网络失败：静默，不写状态，下次启动重试 */
	}

	string tag, url;
	if (!extract_json_string (json, "tag_name", tag) || tag.empty ()) {
		return;
	}
	if (!extract_json_string (json, "html_url", url) || url.empty ()) {
		url = "https://github.com/yu-di-feng/ardour/releases";
	}

	string seen_tag;
	long last_check = 0;
	read_state (seen_tag, last_check);

	/* 记录本次检查时间（tag 仍保留“已提示过”的值） */
	write_state (seen_tag, (long) time (NULL));

	if (tag == seen_tag) {
		return;
	}

	_latest_tag       = tag;
	_latest_url       = url;
	_update_available = true;
	_dispatcher.emit ();
}

void
ForkUpdateCheck::on_result ()
{
	if (!_update_available) {
		return;
	}
	_update_available = false;

	ArdourDialog d (_("Ardour Update"), false, false);
	Gtk::Label l (string_compose (_("Version %1 is available.\n\nYou can download it from:\n%2"),
				_latest_tag, _latest_url));
	l.set_line_wrap (true);
	l.set_padding (12, 6);
	d.get_vbox ()->pack_start (l, Gtk::PACK_SHRINK, 12);
	d.add_button (_("Download"), Gtk::RESPONSE_OK);
	d.add_button (_("Skip"), Gtk::RESPONSE_CANCEL);
	d.set_default_response (Gtk::RESPONSE_OK);
	l.show ();

	const int r = d.run ();
	if (r == Gtk::RESPONSE_OK) {
		PBD::open_uri (_latest_url);
	}

	/* 无论选择哪个，都记录该版本号，避免重复提示 */
	string seen_tag;
	long last_check = 0;
	read_state (seen_tag, last_check);
	write_state (_latest_tag, last_check);
}
