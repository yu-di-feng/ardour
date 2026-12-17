/*
 * 本 fork 的更新检查：启动后查询 GitHub Releases，
 * 有未见过的版本时弹窗提示用户前往下载。
 * 静默失败，不打扰正常使用。
 */

#ifndef __gtk2_ardour_fork_update_check_h__
#define __gtk2_ardour_fork_update_check_h__

#include <string>
#include <glibmm/dispatcher.h>

class ForkUpdateCheck
{
public:
	static ForkUpdateCheck& instance ();
	void schedule (); /* 在主循环 30s 后触发后台检查 */

private:
	ForkUpdateCheck ();
	void start_check ();        /* 主循环内：节流判断 + 启动后台线程 */
	void check_in_background (); /* 线程：HTTP 查询 */
	void on_result ();           /* Dispatcher 回调（主循环）：弹窗 */

	Glib::Dispatcher _dispatcher;
	std::string      _latest_tag;
	std::string      _latest_url;
	bool             _update_available;
};

#endif /* __gtk2_ardour_fork_update_check_h__ */
