/*
 * 本 fork 的更新检查实现。
 * 状态文件记录最近一次成功检查的时间与最近提示过的版本号，
 * 24 小时内不重复请求；查询失败静默。
 * 只对包含本平台产物（macOS: DMG；Windows: 安装器 EXE）的 Release 提示，
 * 其它平台的更新不通知。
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
#include "ardour/revision.h"

#include "ardour_dialog.h"
#include "ardour_http.h"
#include "fork_update_check.h"

using std::string;

static const char* FORK_RELEASES_API   = "https://api.github.com/repos/yu-di-feng/ardour/releases?per_page=30";
static const char* FORK_STATE_FILE     = "last_seen_release";
static const long  FORK_CHECK_INTERVAL = 86400; /* 秒 */

/* 把版本串解析为数值三元组；同时支持本地构建的 git describe 形式
 * （"9.11-113-g88967d2a1b"）与 Release tag（"v9.11.111-zh"） */
static bool
parse_version (string s, long v[3])
{
	if (!s.empty () && (s[0] == 'v' || s[0] == 'V')) {
		s = s.substr (1);
	}
	/* 去掉 describe 形式的结尾提交哈希 */
	const string::size_type ghash = s.rfind ("-g");
	if (ghash != string::npos && s.size () > ghash + 2
	    && s.find_first_not_of ("0123456789abcdef", ghash + 2) == string::npos) {
		s = s.substr (0, ghash);
	}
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

/* 本地构建是否比远端 Release 旧（旧才提示，避免开发机误报） */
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

/* 单个 release 的 JSON 片段中是否包含本平台可用的产物：
 * macOS 只认 DMG，Windows 只认安装器 EXE，其余平台不限定 */
static bool
release_has_platform_asset (const string& chunk)
{
#if defined(PLATFORM_WINDOWS) || defined(__APPLE__)
	const string assets_key = "\"assets\"";
	const string::size_type a = chunk.find (assets_key);
	if (a == string::npos) {
		return false;
	}
	/* 资产列表在 body 之后、下一个 release 之前，取到本片段结尾即可 */
	const string assets = chunk.substr (a);
# if defined(PLATFORM_WINDOWS)
	return assets.find (".exe") != string::npos;
# else /* __APPLE__ */
	return assets.find (".dmg") != string::npos;
# endif
#else
	return true;
#endif
}

/* 在 JSON 中定位 "key"（键与冒号之间可能有空白，GitHub API 返回
 * pretty JSON），返回冒号后第一个引号的位置；找不到返回 npos */
static string::size_type
find_json_value_start (const string& json, string::size_type from, const string& key)
{
	const string::size_type k = json.find (key, from);
	if (k == string::npos) {
		return string::npos;
	}
	const string::size_type colon = json.find (':', k + key.size ());
	if (colon == string::npos) {
		return string::npos;
	}
	string::size_type v = colon + 1;
	while (v < json.size () && (json[v] == ' ' || json[v] == '\t')) {
		++v;
	}
	return (v < json.size () && json[v] == '"') ? v : string::npos;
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

	/* release 列表从新到旧排序，取第一个包含本平台产物的 release；
	 * 纯其它平台的更新（例如只补传了 Windows 安装器）不通知 */
	string tag, url;
	const string tag_key = "\"tag_name\"";
	string::size_type p = 0;
	while (true) {
		const string::size_type t = find_json_value_start (json, p, tag_key);
		if (t == string::npos) {
			break;
		}
		const string::size_type t_end = json.find ('"', t + 1);
		if (t_end == string::npos) {
			break;
		}
		/* 片段要含键本身，供 extract_json_string 提取 tag 与 url */
		const string::size_type key_pos = json.rfind (tag_key, t);
		const string::size_type next = json.find (tag_key, t_end);
		const string chunk = json.substr (key_pos,
		                                  (next == string::npos) ? string::npos : next - key_pos);

		string ct;
		if (extract_json_string (chunk, "tag_name", ct) && !ct.empty ()
		    && release_has_platform_asset (chunk)) {
			tag = ct;
			/* html_url 在 JSON 字段顺序上位于 tag_name 之前，无法在
			 * 块内可靠提取，直接按 tag 构造 release 页面地址 */
			url = "https://github.com/yu-di-feng/ardour/releases/tag/" + ct;
			break;
		}
		p = (next == string::npos) ? string::npos : next;
	}

	if (tag.empty ()) {
		return; /* 没有包含本平台产物的 release */
	}
	if (url.empty ()) {
		url = "https://github.com/yu-di-feng/ardour/releases";
	}

	string seen_tag;
	long last_check = 0;
	read_state (seen_tag, last_check);

	/* 记录本次检查时间（tag 仍保留“已提示过”的值） */
	write_state (seen_tag, (long) time (NULL));

	/* 本地构建不比 Release 旧时不提示（开发机常见） */
	if (!is_newer_version (tag, ARDOUR::revision)) {
		return;
	}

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
