#pragma once
#include<string>
#include<vector>
#include<json.hpp>
using json=nlohmann::json;
/*愚人节版本*/inline const std::vector<std::string> APRIL_FOOLS={
	"25w14craftmine",
	"24w14potato",
	"23w13a_or_b",
	"22w13oneBlockAtATime",
	"20w14∞",
	"3D Shareware v1.34",
	"1.RV-Pre1",
	"15w14a"
};
//路径
inline const std::string CONF_DIR=".agcl";
inline const std::string OPT_FILE=".agcl/options.json";
inline const std::string JAVA_FILE=".agcl/java.json";
inline const std::string GAME_DIR=".agcl/options.d";
//默认配置
inline json config=json::object();
inline json java_data=json::object();
inline json ver_config=json::object();
inline json DEFAULT_OPT=json::object({{"verdiv","1"},{"thread","3"},{"winsz","d"},{"fileck","1"},{"memuse","auto"},{"memmgr","auto"},{"memopt","0"},{"args","d"}});
//存游戏版本
struct GAME{std::string name, ver;};
struct VERSION_ENTRY{std::string id,release_time,type,url;};

inline std::vector<GAME> games;
inline std::vector<VERSION_ENTRY> manifest_entries;
inline bool manifest_loaded=false;
inline bool opt_loaded=false;
inline bool java_loaded=false;
inline bool opt_writable=true;
inline bool java_writable=true;
//语言
inline short lang=0;
//程序路径
inline std::string DIR;
//网址
inline const std::string GITHUB="https://github.com/HardyHowe/AgCl",RICKROLL="https://www.bilibili.com/video/BV1GJ411x7h7";

//显示的文本
inline std::string welcome_text[]={"欢迎使用AgCl启动器!\n想要查看帮助请输入help\n命令+help查看指定命令的帮助"};
inline std::string quote_error[]={"引号不匹配，请检查你输入的命令"};
inline std::string help_0[]={"输入set进入设置\n输入game管理游戏\n输入java管理Java\n输入q退出\n更多帮助请在对应的模式里输入help"};
inline std::string help_1[]={"q\n	返回主界面\nshow\n	显示所有配置\nshow <设置项>\n	显示指定配置\nverdiv <数字>\n	开关全局版本隔离\n	1开启隔离,0关闭隔离\nthread <数字>\n	调整游戏优先级\n	数字支持1~5正整数,数字越大优先级越高,3表示正常\nwinsz <参数>\n	调整窗口大小\n	M最大化，m最小化，f全屏，d默认\n	数字x数字自定义(请勿包含空格)\nfileck <数字>\n	启动前文件校验，强烈建议保持开启!!!\n	1开启(默认),0关闭\nmemuse <参数>\n	调整游戏的内存占用\n	a表示自动调整\n	整数+单位自定义，支持的单位:m和g\n	示例1:memuse 2G\n	示例2:memuse 2560m\n	错误示例:memuse 2.5G\n	提醒:只能精确到1M\nmemmgr <参数>\n	可用参数:g1(G1GC),oz(Original ZGC),gz(Generel ZGC)\n	处理器一般的推荐gz,内存不够的推荐g1\nmemopt <参数>\n	开关启动前的内存优化\n	1开启,0关闭\n	推荐内存不足开启，但是会延长启动时间\nargs <参数>\n	调整JVM启动参数\n	d表示默认(推荐)\n	自定义示例:args -Xmx4G -Xss1M\n	未指定的-Xms/-Xmx/GC会用memuse/memmgr填充"};
inline std::string help_2[]={"输入show列出java,[#]表示选定的java"};
inline std::string help_3[]={"输入show列出版本,输入/版本名进入版本管理"};

inline std::string init_start[]={"初始化中......"};
inline std::string init_ok[]={"初始化完成"};
inline std::string init_fail[]={"初始化失败"};

inline std::string manifest_start[]={"正在获取版本清单......"};
inline std::string manifest_ok[]={"版本清单缓存完成"};
inline std::string manifest_fail[]={"版本清单缓存失败，请检查网络连接"};

inline std::string file_fail[]={"无法打开文件: "};
inline std::string write_fail[]={"文件不可写入: "};
inline std::string json_fail[]={"JSON解析失败: "};
inline std::string options_fail[]={"options.json写入失败"};
inline std::string permission_fail[]={",请检查是否授予足够权限"};
inline std::string dir_fail[]={"无法定位目录或打开失败"};
inline std::string web_fail[]={"无法打开此url\n可能因为默认浏览器配置不正确或权限不足\n可以自行粘贴到浏览器地址栏:"};
inline std::string ver_fail[]={"版本不存在或已被删除: "};
inline std::string unknown_fail[]={"未知错误"};
inline std::string curl_fail[]={"调用curl失败,请检查相关组件和环境变量是否完整"};
inline std::string request_fail[]={"发送请求失败: "};
inline std::string curl_ec[]={"curl退出码: "};
inline std::string version_manifest_fail[]={"无法获取版本列表: "};

inline std::string java_start[]={"正在检查Java......"};
inline std::string java_ok[]={"检查Java:完毕"};
inline std::string java_fail[]={"检查Java:失败"};
inline std::string java_empty[]={"没有找到Java程序\n如果你安装了的话或许要srch一下\n如果srch不到就手动add\n如果连Java都没装好就赶紧去装吧"};
inline std::string unknown_java[]={"Java管理没有这个操作"};
inline std::string java_exists[]={"这个Java已经在列表里了"};
inline std::string java_same[]={"Java列表没有变化"};
inline std::string java_invalid[]={"无法使用这个Java\n请检查路径是否正确"};
inline std::string java_use_auto[]={"已切换为自动选择Java"};
inline std::string java_use_ok[]={"已指定使用的Java"};
inline std::string java_rmv_con[]={"确认要移除Java?"};
//
inline std::string game_start[]={"正在检查游戏版本......"};
inline std::string game_ok[]={"游戏版本扫描完毕"};
inline std::string game_empty[]={"没有找到任何游戏版本\n请检查.minecraft/versions文件夹"};
inline std::string game_invalid[]={"没有这个游戏版本\n输入game show查看游戏版本"};
inline std::string exit5[]={"程序将在5秒后退出"};
inline std::string unknown_cmd[]={"欸，你是不是打错字了？我怎么不记得有这种命令？"};
inline std::string byebye[]={"qwq一定要记得再回来玩mc啊!\n再见!"};
inline std::string back_main[]={"已返回主界面"};
inline std::string back_game[]={"已返回游戏列表"};
inline std::string waste[]={"这条命令后面直接加q，你不白写了吗？\n但是恭喜你触发彩蛋[1]awa"};
inline std::string main_show[]={"这......主界面也能输入show命令吗?\n恭喜你发现彩蛋[2]awa"};
inline std::string java_dir[]={"Java文件夹?\n恭喜你找到彩蛋[4]awa"};

inline std::string unknown_set[]={"没有找到此设置项"};
inline std::string unknown_game[]={"游戏管理没有这个操作"};
inline std::string missing_par[]={"缺少足够参数\n请输入help查看帮助"};
inline std::string error_par[]={"参数错误，请检查输入\n或输入help查看帮助"};
inline std::string too_many_par[]={"参数过多，请检查输入\n提示:如果参数包含空格，记得用\"双引号\""};
inline std::string save_ok[]={"设置成功"};
inline std::string save_fail[]={"保存失败: "};
//
inline std::string too_many_x[]={"x或X只要一个就够了"};
inline std::string leading_zero[]={"输入的数字开头不应该是零"};
inline std::string too_large_num[]={"数字的大小应该<=32767"};
inline std::string out_of_scr[]={"警告:设置尺寸大于屏幕分辨率"};
//
inline std::string help_ver[]={"q\n	返回游戏列表\nshow\n	显示本版本的所有设置\nlaunch\n	启动本版本游戏\ndir\n	打开版本目录\ndir m\n	打开mods目录\ndir r\n	打开资源包目录\ndir w\n	打开存档目录\ndir s\n	打开光影目录\ndel\n	删除本版本(需确认)\nrename <新名>\n	重命名本版本\n<设置项> <值>\n	设置本版本的独立配置(不加set前缀)\n<设置项>\n	清空该独立配置,改为继承全局"};
inline std::string unknown_ver[]={"版本管理没有这个操作"};
inline std::string del_cancel[]={"已取消删除"};
inline std::string rename_ok[]={"重命名成功"};
inline std::string rename_exists[]={"新名字已存在,不能重命名"};
inline std::string del_con[]={"确认要删除"};
inline std::string del_firm[]={"吗?(Y确认，否则取消)"};
inline std::string error_name[]={"非法版本名"};
//
inline std::string _match_many[]={"匹配到多个"};
inline std::string _more_exactly[]={"需要更准确的名称"};
inline std::string _del[]={"已删除"};
inline std::string _add[]={"新增"};
inline std::string _ver[]={"版本"};
inline std::string _games[]={"游戏"};
inline std::string _java[]={"个Java"};
inline std::string _invalid[]={"无效的"};
inline std::string _clean[]={"清理了"};
inline std::string _new[]={"新发现了"};
//
inline std::string launch_json_miss[]={"找不到版本json: "};
inline std::string launch_json_fail[]={"版本json解析失败"};
inline std::string launch_java_pre[]={"找不到适合 "};
inline std::string launch_java_mid[]={" 的Java(需要Java "};
inline std::string launch_java_suf[]={"+)\n请使用 java srch 搜索或 java add <路径> 添加"};
inline std::string launch_no_libs[]={"版本json缺少libraries字段"};
inline std::string launch_no_main[]={"版本json缺少mainClass字段"};
inline std::string launch_fail_pre[]={"启动失败,错误码: "};
inline std::string launch_ok[]={"游戏已启动"};
inline std::string launch_miss_libs_pre[]={"缺少 "};
inline std::string launch_miss_libs_suf[]={" 个库文件,游戏可能无法启动"};

inline std::string native_create_fail[]={"创建native目录失败: "};
inline std::string native_unzip_fail[]={"natives解压失败: "};

inline std::string uninst_confirm[]={"你真的要卸载AgCl么TAT\n输入Y或y卸载TAT"};
inline std::string uninst_cancel[]={"卸载已取消"};
inline std::string uninst_fail[]={"卸载过程中遇到错误"};
inline std::string uninst_deldata[]={"要一并删除.minecraft游戏文件夹吗TAT\n输入Y或y删除TAT"};
inline std::string uninst_fake[]={"正在删除"};
inline std::string uninst_trick[]={"卸载失败awa\n其实手动删掉程序和.agcl\n就相当于卸载啦awa\n你被骗啦!\n恭喜你发现了彩蛋[3]awa"};

inline std::string gets_need_arg[]={"请指定版本号\n先输入getr查看所有Release版本\n示例:gets 1.21.5"};
inline std::string gets_no_snap[]={"未找到版本对应的Snapshot"};
inline std::string rel_empty[]={"获取Release版本失败，请检查网络"};
inline std::string unknown_get[]={"输入getr获取正式版, gets获取预览版, getf获取愚人节版, geta获取远古版"};
inline std::string download_start[]={"开始下载: "};
inline std::string download_url_miss[]={"版本清单缺少url,无法下载: "};
inline std::string download_json_fail[]={"版本json下载失败"};
inline std::string download_ok[]={"下载完成: "};
inline std::string download_partial[]={"部分文件下载失败:"};
