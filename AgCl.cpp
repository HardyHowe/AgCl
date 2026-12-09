//AgCl - A great Craft launcher
//Use ISO C++23
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0600
#include<windows.h>
#ifndef REFIID
typedef GUID IID;
typedef IID *REFIID;
#endif
#include<shellapi.h>
//MinGW兼容
#ifndef KEY_WOW64_64KEY
#define KEY_WOW64_64KEY 0x0100
#endif
#ifndef KEY_WOW64_32KEY
#define KEY_WOW64_32KEY 0x0200
#endif
//TOKEN_ELEVATION
#ifndef TokenElevation
#define TokenElevation ((TOKEN_INFORMATION_CLASS)20)
#endif
//
#include<iostream>
#include<fstream>
#include<string>
#include<vector>
#include<cctype>
#include<cstdio>
#include<cstdlib>
#include<optional>//std::optional
#include<expected>//std::expected
#include<charconv>//std::from_chars
#include<filesystem>
#include<algorithm>//std::sort,std::ranges::sort
#include<functional>//函数调用
#include<psapi.h>
#include<set>
#include "json.hpp"
//愚人节版本
const std::set<std::string> APRIL_FOOLS={
	"15w14a",
	"1.RV-Pre1",
	"3D Shareware v1.34",
	"20w14∞",
	"22w13oneBlockAtATime",
	"23w13a_or_b",
	"24w14potato"
};
//
namespace fs=std::filesystem;
using json=nlohmann::json;
//
//
//
//----------全局变量----------
json config=json::object();
json java_data=json::object();
json ver_config=json::object();
bool ver_loaded=false;
//路径
const std::string CONF_DIR=".agcl";
const std::string OPT_FILE=".agcl/options.json";
const std::string JAVA_FILE=".agcl/java.json";
const std::string GAME_DIR=".agcl/options.d";
//存游戏版本
struct GAME{std::string name, ver;};
std::vector<GAME> games;
bool opt_loaded=false;
bool java_loaded=false;
bool opt_writable=true;
bool java_writable=true;
//语言
short lang=0;
//程序路径
std::string DIR;
const std::string GITHUB="https://github.com/HardyHowe/AgCl",RICKROLL="https://www.bilibili.com/video/BV1GJ411x7h7";
//显示的文本
std::string welcome_text[]={"欢迎使用AgCl启动器!\n想要查看帮助请输入help\n命令+help查看指定命令的帮助"};
std::string quote_error[]={"引号不匹配，请检查你输入的命令"};
std::string help_0[]={"输入set进入设置\n输入game管理游戏\n输入java管理Java\n输入q退出\n更多帮助请在对应的模式里输入help"};
std::string help_1[]={"q\n	返回主界面\nshow\n	显示所有配置\nshow <设置项>\n	显示指定配置\nverdiv <数字>\n	开关全局版本隔离\n	1开启隔离,0关闭隔离\nthread <数字>\n	调整游戏优先级\n	数字支持1~5正整数,数字越大优先级越高,3表示正常\nwinsz <参数>\n	调整窗口大小\n	M最大化，m最小化，f全屏，d默认\n	数字x数字自定义(请勿包含空格)\nfileck <数字>\n	启动前文件校验，强烈建议保持开启!!!\n	1开启(默认),0关闭\nmemuse <参数>\n	调整游戏的内存占用\n	a表示自动调整\n	整数+单位自定义，支持的单位:m和g\n	示例1:memuse 2G\n	示例2:memuse 2560m\n	错误示例:memuse 2.5G\n	提醒:只能精确到1M\nmemmgr <参数>\n	可用参数:g1(G1GC),oz(Original ZGC),gz(Generel ZGC)\n	处理器一般的推荐gz,内存不够的推荐g1\nmemopt <参数>\n	开关启动前的内存优化\n	1开启,0关闭\n	推荐内存不足开启，但是会延长启动时间\nargs <参数>\n	调整JVM启动参数\n	d表示默认(推荐)\n	自定义示例:args -Xmx4G -Xss1M\n	未指定的-Xms/-Xmx/GC会用memuse/memmgr填充"};
std::string help_2[]={"输入show列出java,[#]表示选定的java"};
std::string help_3[]={"输入show列出版本,输入/版本名进入版本管理"};

std::string init_start[]={"初始化中......"};
std::string init_ok[]={"初始化完成"};
std::string init_fail[]={"初始化失败"};

std::string file_fail[]={"无法打开文件: "};
std::string write_fail[]={"文件不可写入: "};
std::string json_fail[]={"JSON解析失败: "};
std::string options_fail[]={"options.json写入失败"};
std::string permission_fail[]={",请检查是否授予足够权限"};
std::string dir_fail[]={"无法定位目录或打开失败"};
std::string web_fail[]={"无法打开此url\n可能因为默认浏览器配置不正确或权限不足\n可以自行粘贴到浏览器地址栏:"};
std::string ver_fail[]={"版本不存在或已被删除: "};
std::string unknown_fail[]={"未知错误"};
std::string curl_fail[]={"调用curl失败,请检查相关组件和环境变量是否完整"};
std::string request_fail[]={"发送请求失败: "};
std::string curl_ec[]={"curl退出码: "};
std::string version_manifest_fail[]={"无法获取版本列表: "};

std::string java_start[]={"正在检查Java......"};
std::string java_ok[]={"检查Java:完毕"};
std::string java_fail[]={"检查Java:失败"};
std::string java_empty[]={"没有找到Java程序\n如果你安装了的话或许要srch一下\n如果srch不到就手动add\n如果连Java都没装好就赶紧去装吧"};
std::string unknown_java[]={"Java管理没有这个操作"};
std::string java_exists[]={"这个Java已经在列表里了"};
std::string java_same[]={"Java列表没有变化"};
std::string java_invalid[]={"无法使用这个Java\n请检查路径是否正确"};
std::string java_use_auto[]={"已切换为自动选择Java"};
std::string java_use_ok[]={"已指定使用的Java"};
std::string java_rmv_con[]={"确认要移除Java?"};
//
std::string game_start[]={"正在检查游戏版本......"};
std::string game_ok[]={"游戏版本扫描完毕"};
std::string game_empty[]={"没有找到任何游戏版本\n请检查.minecraft/versions文件夹"};
std::string game_invalid[]={"没有这个游戏版本\n输入game show查看游戏版本"};
std::string exit5[]={"程序将在5秒后退出"};
std::string unknown_cmd[]={"欸，你是不是打错字了？我怎么不记得有这种命令？"};
std::string byebye[]={"qwq一定要记得再回来玩mc啊!\n再见!"};
std::string back_main[]={"已返回主界面"};
std::string back_game[]={"已返回游戏列表"};
std::string waste[]={"这条命令后面直接加q，你不白写了吗？\n但是恭喜你触发彩蛋[1]awa"};
std::string main_show[]={"这......主界面也能输入show命令吗?\n恭喜你发现彩蛋[2]awa"};
std::string java_dir[]={"Java文件夹?\n恭喜你找到彩蛋[4]awa"};

std::string unknown_set[]={"没有找到此设置项"};
std::string unknown_game[]={"游戏管理没有这个操作"};
std::string missing_par[]={"缺少足够参数\n请输入help查看帮助"};
std::string error_par[]={"参数错误，请检查输入\n或输入help查看帮助"};
std::string too_many_par[]={"参数过多，请检查输入\n提示:如果参数包含空格，记得用\"双引号\""};
std::string save_ok[]={"设置成功"};
std::string save_fail[]={"保存失败: "};
//
std::string too_many_x[]={"x或X只要一个就够了"};
std::string leading_zero[]={"输入的数字开头不应该是零"};
std::string too_large_num[]={"数字的大小应该<=32767"};
std::string out_of_scr[]={"警告:设置尺寸大于屏幕分辨率"};
//
std::string help_ver[]={"q\n	返回游戏列表\nshow\n	显示本版本的所有设置\nlaunch\n	启动本版本游戏\ndir\n	打开版本目录\ndir m\n	打开mods目录\ndir r\n	打开资源包目录\ndir w\n	打开存档目录\ndir s\n	打开光影目录\ndel\n	删除本版本(需确认)\nrename <新名>\n	重命名本版本\n<设置项> <值>\n	设置本版本的独立配置(不加set前缀)\n<设置项>\n	清空该独立配置,改为继承全局"};
std::string unknown_ver[]={"版本管理没有这个操作"};
std::string del_cancel[]={"已取消删除"};
std::string rename_ok[]={"重命名成功"};
std::string rename_exists[]={"新名字已存在,不能重命名"};
std::string del_con[]={"确认要删除"};
std::string del_firm[]={"吗?(Y确认，否则取消)"};
std::string error_name[]={"非法版本名"};
//
std::string MATCH_MANY[]={"匹配到多个"};
std::string MORE_EXACTLY[]={"需要更准确的名称"};
std::string DEL[]={"已删除"};
std::string ADD[]={"新增"};
std::string VER[]={"版本"};
std::string GAMES[]={"游戏"};
std::string _JAVA[]={"个Java"};
std::string INVALID[]={"无效的"};
std::string CLEAN[]={"清理了"};
std::string NEW[]={"新发现了"};
//
std::string launch_json_miss[]={"找不到版本json: "};
std::string launch_json_fail[]={"版本json解析失败"};
std::string launch_java_pre[]={"找不到适合 "};
std::string launch_java_mid[]={" 的Java(需要Java "};
std::string launch_java_suf[]={"+)\n请使用 java srch 搜索或 java add <路径> 添加"};
std::string launch_no_libs[]={"版本json缺少libraries字段"};
std::string launch_no_main[]={"版本json缺少mainClass字段"};
std::string launch_fail_pre[]={"启动失败,错误码: "};
std::string launch_ok[]={"游戏已启动"};
std::string launch_miss_libs_pre[]={"缺少 "};
std::string launch_miss_libs_suf[]={" 个库文件,游戏可能无法启动"};

std::string native_create_fail[]={"创建native目录失败: "};
std::string native_unzip_fail[]={"natives解压失败: "};

std::string uninst_confirm[]={"你真的要卸载AgCl么TAT\n输入Y或y卸载TAT"};
std::string uninst_cancel[]={"卸载已取消"};
std::string uninst_fail[]={"卸载过程中遇到错误"};
std::string uninst_deldata[]={"要一并删除.minecraft游戏文件夹吗TAT\n输入Y或y删除TAT"};
std::string uninst_fake[]={"正在删除"};
std::string uninst_trick[]={"卸载失败awa\n其实手动删掉程序和.agcl\n就相当于卸载啦awa\n你被骗啦!\n恭喜你发现了彩蛋[3]awa"};
//
//
//----------一堆函数----------
//将UTF-8转为wchar_t
std::wstring utf8_to_wstring(const std::string &s){
	if(s.empty()) return L"";
	int len=MultiByteToWideChar(CP_UTF8,0,s.c_str(),(int)s.size(),nullptr,0);
	if(len<=0) return L"";
	std::wstring w(len,L'\0');
	MultiByteToWideChar(CP_UTF8,0,s.c_str(),(int)s.size(),&w[0],len);
	return w;
}
//wchar_t->UTF-8（utf8_to_wstring反向）
std::string wstring_to_utf8(const std::wstring &w){
	if(w.empty()) return "";
	int len=WideCharToMultiByte(CP_UTF8,0,w.c_str(),(int)w.size(),nullptr,0,nullptr,nullptr);
	if(len<=0) return "";
	std::string s(len,'\0');
	WideCharToMultiByte(CP_UTF8,0,w.c_str(),(int)w.size(),&s[0],len,nullptr,nullptr);
	return s;
}
//文本输入，成功返回true
bool ipt(std::string &sinput,const std::string &type){
	printf("%s>",type.c_str());
	fflush(stdout);
	if(!std::getline(std::cin,sinput)) return false;
	return true;
}
//文本输出
void spr(const std::string *arr){printf("%s\n",arr[lang].c_str());}
void spr(const std::string &s){printf("%s\n",s.c_str());}
//按空格分割字符串成vector
std::vector<std::string> split_by_space(const std::string &s){
	std::vector<std::string> v;
	std::string cur;
	for(char c:s){
		if(c!=' ') cur+=c;
		else if(!cur.empty()){
			v.push_back(cur);
			cur.clear();
		}
	}
	if(!cur.empty()) v.push_back(cur);
	return v;
}
//通配*匹配任意字符序列,?匹配单字符
bool wildcard_match(const std::string &pattern,const std::string &str){
	size_t p=0,s=0,star_p=std::string::npos,star_s=0;
	while(s<str.size()){
		if(p<pattern.size()&&(pattern[p]=='?'||pattern[p]==str[s])){p++;s++;}
		else if(p<pattern.size()&&pattern[p]=='*'){star_p=p++;star_s=s;}
		else if(star_p!=std::string::npos){p=star_p+1;s=++star_s;}
		else return false;
	}
	while(p<pattern.size()&&pattern[p]=='*') p++;
	return p==pattern.size();
}
//展开含通配符路径,通配符只在单个路径段内生效,不跨目录分隔符
std::vector<std::string> expand_wildcard_path(const std::string &pattern){
	std::vector<std::string> result;
	//无通配符,原样返回
	if(!pattern.contains('*')&&!pattern.contains('?')){
		result.push_back(pattern);
		return result;
	}
	//按分隔符分段
	std::vector<std::string> parts;
	std::string cur;
	for(char c:pattern){
		if(c=='\\'||c=='/'){parts.push_back(cur);cur.clear();}
		else cur+=c;
	}
	if(!cur.empty()) parts.push_back(cur);
	if(parts.size()<2) return result;//至少 "C:" + 一段
	
	std::vector<std::string> paths;
	paths.push_back(parts[0]);//"C:" 或 "\\\\server\\share"
	for(size_t i=1;i<parts.size();i++){
		std::vector<std::string> next;
		bool has_wild=parts[i].contains('*')||parts[i].contains('?');
		bool is_last=(i==parts.size()-1);
		for(const auto &base:paths){
			std::string sub=base+"/"+parts[i];
			if(!has_wild){next.push_back(sub);continue;}
			//该段含通配,用FindFirstFileW枚举(只在段内匹配,不跨\)
			WIN32_FIND_DATAW fd;
			HANDLE h=FindFirstFileW(utf8_to_wstring(sub).c_str(),&fd);
			if(h==INVALID_HANDLE_VALUE) continue;
			do{
				if(wcscmp(fd.cFileName,L".")==0||wcscmp(fd.cFileName,L"..")==0) continue;
				//中间段必须是目录(后面还要拼\xxx)
				if(!is_last&&!(fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)) continue;
				next.push_back(base+"/"+wstring_to_utf8(fd.cFileName));
			}while(FindNextFileW(h,&fd));
			FindClose(h);
		}
		paths.swap(next);
		if(paths.empty()) break;
	}
	return paths;
}
//5秒退出
void exit0(){
	spr(exit5);
	Sleep(5000);
	exit(0);
}
//检查版本存在
bool remain(const std::string &ver){
	std::error_code ec;
	return !ver.empty()&&fs::is_directory(".minecraft/versions/"+ver,ec);
}
//解析非负整数索引,合法且<max返回true
bool parse_index(const std::string &s,int &idx,int max){
	if(s.empty()) return false;
	if(s.size()>1&&s[0]=='0') return false;
	idx=0;
	for(char c:s){
		if(c<'0'||c>'9') return false;
		if(idx>(INT_MAX-9)/10) return false;
		idx=idx*10+(c-'0');
		if(idx>=max) return false;//防溢出
	}
	return true;
}
//将配置写入json文件
bool save_json_to_file(const std::string &path,const json &j){
	std::ofstream fout(path);
	if(!fout.is_open()) return false;
	fout<<j.dump(4);
	return true;
}
//从json文件中读取配置
std::expected<json,std::string> load_json_from_file(const std::string &path){
	std::ifstream fin(path);
	if(!fin.is_open()){return std::unexpected(file_fail[lang]+path);}
	json out;
	try{fin>>out;}catch(json::exception &e){return std::unexpected(std::string(json_fail[lang])+e.what());}
	return out;
}
//获取JSON:官方v2-BMCLAPIv2-官方v1-BMCLAPIv1
std::expected<json,std::string> fetch_version_manifest(){
	const std::vector<std::string> urls={"https://launchermeta.mojang.com/mc/game/version_manifest_v2.json","https://bmclapi2.bangbang93.com/mc/game/version_manifest_v2.json","https://launchermeta.mojang.com/mc/game/version_manifest.json","https://bmclapi2.bangbang93.com/mc/game/version_manifest.json"};
	std::string last_err=unknown_fail[lang];
	for(const auto &url:urls){
		for(int attempt=1;attempt<=3;attempt++){
			//-L跟随重定向,-sS静默但显示错误,-f:HTTP错误返回非零
			//--connect-timeout,--max-time防卡死,-A设置UA避免被WAF拦截
			std::string cmd="curl -L -sS -f --connect-timeout 5 --max-time 20 -A \"AgCl/1.0\" \""+url+"\"";
			FILE *pipe=_popen(cmd.c_str(),"r");
			if(!pipe){
				//_popen本身失败是环境问题,重试同样会失败,直接换下一个URL
				last_err=curl_fail[lang];
				break;
			}
			std::string output;
			char buf[4096];
			while(fgets(buf,sizeof(buf),pipe)) output+=buf;
			int code=_pclose(pipe);
			if(code!=0||output.empty()){
				//网络层失败connection reset,超时,HTTP错误
				last_err=request_fail[lang]+url+" ("+curl_ec[lang]+std::to_string(code)+")";
				if(attempt<3) Sleep(500);
				continue;
			}
			try{
				return json::parse(output);
			}catch(json::exception &e){
				//内容可能被截断,重试一次
				last_err=json_fail[lang]+url+" ("+e.what()+")";
				if(attempt<3) Sleep(500);
			}
		}
	}
	return std::unexpected(version_manifest_fail[lang]+last_err);
}
//解析"X.Y"/"X.Y.Z",失败false
struct ParsedVer{
	int major=-1,minor=-1,patch=-1;
	bool ok=false;
};ParsedVer parse_ver(const std::string &id){
	ParsedVer p;
	size_t i=0;
	auto read_int=[&](int &out)->bool{
		size_t start=i;
		out=0;
		while(i<id.size()&&std::isdigit(static_cast<unsigned char>(id[i]))){
			out=out*10+(id[i]-'0');
			i++;
		}
		return i>start;
	};
	if(!read_int(p.major)) return p;
	if(i>=id.size()||id[i]!='.') return p;
	i++;
	if(!read_int(p.minor)) return p;
	if(i<id.size()&&id[i]=='.'){
		i++;
		if(!read_int(p.patch)) return p;
	}
	//排除-rc,-pre
	if(i<id.size()) return p;
	p.ok=true;
	return p;
}
//解析预览版
struct VersionEntry{
	std::string id;
	std::string releaseTime;
	std::string type;
};
//解析预览版的正式版前缀,失败空串
std::string prefix_ver(const std::string &id){
	size_t p=id.find('-');
	if(p==std::string::npos) return "";
	std::string pre=id.substr(0,p);
	//匹配\d+\.\d+(\.\d+)?
	int dots=0;
	for(char c:pre){
		if(c=='.') dots++;
		else if(!std::isdigit(static_cast<unsigned char>(c))) return "";
	}
	if(dots<1||dots>2) return "";
	return pre;
}
//快照计算归属版本
std::map<std::string,std::string> build_snapshot_owners(const std::vector<VersionEntry> &all){
	std::map<std::string,std::string> owner;
	//先按releaseTime升序排一份
	std::vector<VersionEntry> sorted=all;
	std::sort(sorted.begin(),sorted.end(),[](const VersionEntry &a,const VersionEntry &b){
		return a.releaseTime<b.releaseTime;
	});
	
	for(size_t i=0;i<sorted.size();i++){
		const auto &e=sorted[i];
		if(e.type!="snapshot") continue;
		if(APRIL_FOOLS.contains(e.id)) continue;
		
		//id有前缀
		std::string pre=prefix_ver(e.id);
		if(!pre.empty()){
			owner[e.id]=pre;
			continue;
		}
		//否则找release
		std::string belong;
		for(size_t j=i+1;j<sorted.size();j++){
			if(sorted[j].type=="release"){
				belong=sorted[j].id;
				break;
			}
		}
		owner[e.id]=belong.empty()?"unknown":belong;
	}
	return owner;
}

//打开网址
bool web(const std::string &url){
	if(url.empty()) return false;
	if(!url.starts_with("http://")&&!url.starts_with("https://")) return false;
	HINSTANCE r=ShellExecuteW(nullptr,L"open",utf8_to_wstring(url).c_str(),nullptr,nullptr,SW_SHOWNORMAL);
	return (INT_PTR)r>32;
}
//打开文件夹,失败返回false
bool dir(const std::string &folder){
	if(folder.empty()) return false;
	HINSTANCE r=ShellExecuteW(nullptr,L"open",utf8_to_wstring(folder).c_str(),nullptr,nullptr,SW_SHOWNORMAL);
	return (INT_PTR)r>32;//>32表示成功
}
//初始化
bool init(){
	std::error_code ec;
	wchar_t buf[MAX_PATH];
	DWORD len=GetModuleFileNameW(nullptr,buf,MAX_PATH);
	if(len==0||len==MAX_PATH){
		spr(init_fail[lang]+dir_fail[lang]);
		return false;
	}
	wchar_t *p=wcsrchr(buf,L'\\');
	if(!p){
		spr(init_fail[lang]+dir_fail[lang]);
		return false;
	}
	*p=L'\0';//截掉文件名,保留目录
	DIR=wstring_to_utf8(buf);
	//数据目录
	fs::create_directory(CONF_DIR,ec);
	fs::create_directory(GAME_DIR,ec);
	//options.json
	if(!fs::is_regular_file(OPT_FILE,ec)){
		std::ofstream fout(OPT_FILE);
		if(fout.is_open()){
			json def={{"verdiv","1"},{"thread","3"},{"winsz","d"},{"fileck","1"},{"memuse","auto"},{"memmgr","auto"},{"memopt","0"},{"args","d"}};
			fout<<def.dump(4);
		}
	}
	//java.json
	if(!fs::is_regular_file(JAVA_FILE,ec)){
		std::ofstream fout(JAVA_FILE);
		if(fout.is_open()){
			json def={{"list",json::array()},{"use","auto"}};
			fout<<def.dump(4);
		}
	}
	//.minecraft
	if(!fs::is_directory(".minecraft",ec)) fs::create_directory(".minecraft",ec);
	if(!(fs::is_regular_file(OPT_FILE,ec)&&fs::is_regular_file(JAVA_FILE,ec)&&fs::is_directory(GAME_DIR,ec)&&fs::is_directory(".minecraft",ec))){
		spr(init_fail[lang]+file_fail[lang]);
		return false;
	}
	//确认文件存在
	return true;
}
//扫描java
std::vector<std::string> scan_registry_java(){
	std::vector<std::string> result;
	const std::vector<std::wstring> roots={
		L"SOFTWARE\\JavaSoft\\JDK",
		L"SOFTWARE\\JavaSoft\\Java Development Kit",
		L"SOFTWARE\\JavaSoft\\Java Runtime Environment",
		L"SOFTWARE\\Eclipse Adoptium\\JDK",
		L"SOFTWARE\\Eclipse Foundation\\JDK",
		L"SOFTWARE\\AdoptOpenJDK\\JDK",
		L"SOFTWARE\\Microsoft\\JDK",
		L"SOFTWARE\\Azul Systems\\Zulu",
		L"SOFTWARE\\Amazon Corretto",
		L"SOFTWARE\\BellSoft\\Liberica",
		L"SOFTWARE\\Semeru\\OpenJDK"
	};
	for(const auto &root:roots){
		for(DWORD view:{KEY_WOW64_64KEY,KEY_WOW64_32KEY}){
			HKEY hRoot=nullptr;
			if(RegOpenKeyExW(HKEY_LOCAL_MACHINE,root.c_str(),0,KEY_READ|view,&hRoot)!=ERROR_SUCCESS) continue;
			DWORD index=0;
			wchar_t subkey[256];
			while(true){
				DWORD subkey_len=256;//重置
				LONG rc=RegEnumKeyExW(hRoot,index,subkey,&subkey_len,nullptr,nullptr,nullptr,nullptr);
				if(rc!=ERROR_SUCCESS) break;
				std::wstring version_key=root+L"\\"+subkey;
				HKEY hVer=nullptr;
				if(RegOpenKeyExW(HKEY_LOCAL_MACHINE,version_key.c_str(),0,KEY_READ|view,&hVer)==ERROR_SUCCESS){
					// 两段式：先问大小，再读
					DWORD size=0,type=0;
					if(RegQueryValueExW(hVer,L"JavaHome",nullptr,&type,nullptr,&size)==ERROR_SUCCESS&&type==REG_SZ&&size>=sizeof(wchar_t)){
						std::wstring home(size/sizeof(wchar_t),L'\0');
						if(RegQueryValueExW(hVer,L"JavaHome",nullptr,&type,reinterpret_cast<LPBYTE>(&home[0]),&size)==ERROR_SUCCESS){
							while(!home.empty()&&home.back()==L'\0') home.pop_back();
							if(!home.empty()){
								std::wstring exe=home+L"\\bin\\java.exe";
								result.push_back(wstring_to_utf8(exe));
							}
						}
					}
					RegCloseKey(hVer);
				}
				index++;
			}
			RegCloseKey(hRoot);
		}
	}
	return result;
}
//版本解析比较,失败或数值过大false
static bool parse_uint(const std::string &s,size_t &i,long long &out){
	size_t start=i;
	long long v=0;
	while(i<s.size()&&std::isdigit(static_cast<unsigned char>(s[i]))){
		v*=10;
		v+=(s[i]-'0');
		if(v>100000000LL) return false;//防溢出
		i++;
	}
	if(i==start) return false;
	out=v;
	return true;
}
//正式版/预发布/RC
struct RelVer{
	long long num[3]={0,0,0};//主.次.补丁
	int stage=0;//0=正式,1=rc,2=pre,越小越新
	long long stageNum=0;
	bool ok=false;
};static RelVer parse_release(const std::string &s){
	RelVer r;
	size_t i=0;
	long long v;
	if(s.empty()||!std::isdigit(static_cast<unsigned char>(s[0]))) return r;
	if(!parse_uint(s,i,v)) return r;//第一段必须能解析
	r.num[0]=v;
	if(i<s.size()&&(s[i]=='w'||s[i]=='W')) return r;//快照格式
	if(i<s.size()&&s[i]=='.') i++;//一个点
	else{
		r.ok=true;
		return r;
	}//主版本无后缀
	if(parse_uint(s,i,v)){
		r.num[1]=v;
		if(i<s.size()&&s[i]=='.') i++;
	}
	if(parse_uint(s,i,v)) r.num[2]=v;
	//后缀-pre1/-rc1/pre1/rc1
	if(i<s.size()){
		std::string t=s.substr(i);
		if(!t.empty()&&t[0]=='-') t=t.substr(1);
		if(t.starts_with("pre")){
			r.stage=2;
			t=t.substr(3);
		}
		else if(t.starts_with("rc")){
			r.stage=1;
			t=t.substr(2);
		}
		if(!t.empty()){
			size_t j=0;
			long long n;
			if(parse_uint(t,j,n)) r.stageNum=n;
		}
	}
	r.ok=true;
	return r;
}
static int cmp_release(const RelVer &a, const RelVer &b){
	for(int k=0;k<3;++k) if(a.num[k]!=b.num[k]) return a.num[k]<b.num[k]?-1:1;
	if(a.stage!=b.stage) return a.stage>b.stage?-1:1;//正式>rc>pre
	if(a.stageNum!=b.stageNum) return a.stageNum<b.stageNum?-1:1;
	return 0;
}
//快照24w14a形如<year>w<week><letter>
struct SnapVer{
	long long year=0,week=0;
	char letter=' ';
	bool ok=false;
};static SnapVer parse_snapshot(const std::string &s){
	SnapVer r;
	size_t i=0;
	long long y,w;
	if(!parse_uint(s,i,y)) return r;
	if(i>=s.size()||(s[i]!='w'&&s[i]!='W')) return r;
	i++;
	if(!parse_uint(s,i,w)) return r;
	if(i<s.size()) r.letter=static_cast<char>(std::tolower(static_cast<unsigned char>(s[i])));
	r.year=y;
	r.week=w;
	r.ok=true;
	return r;
}
bool version_compare(const std::string &a,const std::string &b){
	RelVer ra=parse_release(a),rb=parse_release(b);
	if(ra.ok&&rb.ok){
		int c=cmp_release(ra,rb);
		if(c!=0) return c<0;
		return a<b;//完全相等则不变
	}
	SnapVer sa=parse_snapshot(a),sb=parse_snapshot(b);
	if(sa.ok&&sb.ok){
		if(sa.year!=sb.year) return sa.year<sb.year;
		if(sa.week!=sb.week) return sa.week<sb.week;
		if(sa.letter!=sb.letter) return sa.letter<sb.letter;
		return a<b;
	}
	//混合类型(正式-快照或无法解析)
	return a<b;
}
//扫描minecraft游戏版本
std::vector<GAME> scan_games(){
	std::vector<GAME> result;
	std::error_code ec;
	fs::path vdir=".minecraft/versions";
	if(!fs::is_directory(vdir,ec)) return result;
	for(const auto &entry:fs::directory_iterator(vdir,ec)){
		if(!entry.is_directory()) continue;
		std::string name=entry.path().filename().string();
		fs::path jpath=entry.path()/(name+".json");
		//默认用目录名作版本,读取json里的id覆盖
		std::string version=name;
		try{
			std::ifstream fin(jpath);
			if(fin.is_open()){
				json j;
				fin>>j;
				if(j.contains("id")&&j["id"].is_string()) version=j["id"].get<std::string>();
			}
		}catch(json::exception&){}
		GAME g;
		g.name=name;
		g.ver=version;
		result.push_back(g);
	}
	std::ranges::sort(result,[](const GAME &a,const GAME &b){return version_compare(a.ver,b.ver);});
	return result;
}
//解析"java version\"1.8.0_381\""或"openjdk version\"17.0.8\"",返回主版本号(8/11/17/21),失败返回0
int parse_java_version_output(const std::string &out){
	size_t p=out.find("version \"");
	if(p==std::string::npos) return 0;
	p+=9;//跳过"version\""
	std::string v;
	while(p<out.size()&&out[p]!='"'&&out[p]!='.') v+=out[p++];
	if(v.empty()) return 0;
	if(v=="1"){
		//"1.8.0"格式,主版本是8
		if(p<out.size()&&out[p]=='.'){
			p++;
			int major=0;
			while(p<out.size()&&std::isdigit(out[p])) major=major*10+(out[p++]-'0');
			return major;
		}
		return 0;
	}
	int major=0;
	for(char c:v) major=major*10+(c-'0');
	return major;
}
//检测java程序可用性,可用时通过version返回主版本号(如"8"/"17"/"21")
bool check_java_runs(const std::string &exe_path,std::string &version){
	version.clear();
	if(exe_path.empty()) return false;
	std::error_code ec;
	if(!fs::is_regular_file(exe_path,ec)) return false;
	
	STARTUPINFOW si;
	PROCESS_INFORMATION pi;
	ZeroMemory(&si,sizeof(si));
	si.cb=sizeof(si);
	ZeroMemory(&pi,sizeof(pi));
	
	//建管道,捕获子进程stdout/stderr
	SECURITY_ATTRIBUTES sa;
	sa.nLength=sizeof(sa);
	sa.lpSecurityDescriptor=nullptr;
	sa.bInheritHandle=TRUE;
	HANDLE hRead=nullptr,hWrite=nullptr;
	if(!CreatePipe(&hRead,&hWrite,&sa,0)) return false;
	SetHandleInformation(hRead,HANDLE_FLAG_INHERIT,0);//读端不继承
	
	si.dwFlags=STARTF_USESTDHANDLES|STARTF_USESHOWWINDOW;
	si.wShowWindow=SW_HIDE;
	si.hStdOutput=hWrite;
	si.hStdError=hWrite;
	si.hStdInput=nullptr;
	
	DWORD flags=CREATE_NO_WINDOW;
	std::wstring wpath=utf8_to_wstring(exe_path);
	std::wstring cmd=L"\""+wpath+L"\" -version";
	std::vector<wchar_t> buf(cmd.begin(),cmd.end());
	buf.push_back(L'\0');
	
	CloseHandle(hWrite);//父进程关写端,否则ReadFile读不到EOF
	
	if(!CreateProcessW(nullptr,buf.data(),nullptr,nullptr,TRUE,flags,nullptr,nullptr,&si,&pi)){
		CloseHandle(hRead);
		return false;
	}
	
	//读输出
	std::string out;
	char rbuf[512];
	DWORD rd=0;
	while(ReadFile(hRead,rbuf,sizeof(rbuf),&rd,nullptr)&&rd>0) out.append(rbuf,rd);
	CloseHandle(hRead);
	
	//等待进程退出,超时强杀
	DWORD wait=WaitForSingleObject(pi.hProcess,3000);
	DWORD exit_code=1;
	bool usable=false;
	if(wait==WAIT_OBJECT_0){
		GetExitCodeProcess(pi.hProcess,&exit_code);
		usable=(exit_code==0);
	}
	else if(wait==WAIT_TIMEOUT){
		TerminateProcess(pi.hProcess,1);
		WaitForSingleObject(pi.hProcess,1000);
	}
	CloseHandle(pi.hProcess);
	CloseHandle(pi.hThread);
	
	if(usable){
		int major=parse_java_version_output(out);
		if(major>0) version=std::to_string(major);
	}
	return usable;
}
//加载java列表
bool load_java(){
	java_loaded=true;
	auto r=load_json_from_file(JAVA_FILE);
	if(!r){
		java_data=json::object({{"list",json::array()},{"use","auto"}});
		java_writable=!fs::exists(JAVA_FILE);
		return false;
	}
	java_data=*r;
	if(!java_data.is_object()) java_data=json::object();
	if(!java_data.contains("list")||!java_data["list"].is_array()) java_data["list"]=json::array();
	if(!java_data.contains("use")||!java_data["use"].is_string()) java_data["use"]="auto";
	java_writable=true;
	return true;
}
//保存java列表
bool save_java(){
	if(!java_loaded) load_java();
	if(!java_writable) return false;
	return save_json_to_file(JAVA_FILE,java_data);
}
//同步结果
struct SyncResult{unsigned short added=0,removed=0;};
//启动时同步Java列表:注册表新增的加入,现有条目验证失败则移除
bool sync_java(SyncResult &res,bool quick=false){
	res.added=0;
	res.removed=0;
	if(!java_loaded) load_java();
	if(!java_data.contains("list")||!java_data["list"].is_array()) return false;
	auto &list=java_data["list"];
	std::string cur_use=java_data.value("use",std::string("auto"));
	std::error_code ec;
	//1.验证现有条目:不可用的移除
	for(auto it=list.begin();it!=list.end();){
		std::string path,ver;
		if(it->is_object()){
			path=it->value("path","");
			ver=it->value("version","");
		}
		bool ok=false;
		if(!path.empty()&&fs::is_regular_file(path,ec)){
			if(quick&&!ver.empty()) ok=true;//快检:文件在且有缓存版本号即认为可用
			else ok=check_java_runs(path,ver);
		}
		if(!ok){
			if(!path.empty()&&cur_use==path) java_data["use"]="auto";
			it=list.erase(it);
			res.removed++;
		}
		else{
			if(!quick&&it->is_object()) (*it)["version"]=ver;//全检时回写版本号
			it++;
		}
	}
	//2.从注册表扫描,去重后加入
	std::vector<std::string> candidates=scan_registry_java();
	for(const auto &exe:candidates){
		bool exists=std::ranges::any_of(list,[&](const json &item){
			return item.is_object()&&item.contains("path")&&item["path"].is_string()
			&&item["path"].get<std::string>()==exe;
		});
		std::string ver;
		if(exists) continue;
		if(check_java_runs(exe,ver)){//新条目必须完整检测一次
			json entry=json::object();
			entry["path"]=exe;
			entry["version"]=ver;
			entry["arch"]="";
			list.push_back(entry);
			res.added++;
		}
	}
	return true;
}
int get_required_java(const std::string &ver){
	std::string jpath=".minecraft/versions/"+ver+"/"+ver+".json";
	std::ifstream fin(jpath);
	if(fin.is_open()){
		try{
			json j; fin>>j;
			if(j.contains("javaVersion")&&j["javaVersion"].is_object()){
				auto &jv=j["javaVersion"];
				if(jv.contains("majorVersion")&&jv["majorVersion"].is_number()) return jv["majorVersion"].get<int>();
			}
		}catch(json::exception&){}
	}
	RelVer r=parse_release(ver);
	if(!r.ok) return 8;
	if(r.num[0]==1){
		if(r.num[1]>20) return 21;
		if(r.num[1]==20&&r.num[2]>=5) return 21;
		if(r.num[1]>=18) return 17;
		if(r.num[1]>=17) return 16;
	}
	return 8;
}
std::string select_java(const std::string &ver){
	std::string use=java_data.value("use","auto");
	if(use!="auto"&&fs::is_regular_file(use)) return use;//用户指定
	//auto:选满足要求的最小主版本
	int require=get_required_java(ver);
	std::string best;
	int best_ver=999;
	for(auto &item:java_data["list"]){
		std::string p=item.value("path","");
		std::string v=item.value("version","");
		if(p.empty()||v.empty()) continue;
		int major=0;
		for(char c:v) major=major*10+(c-'0');
		if(major>=require&&major<best_ver){
			best=p;
			best_ver=major;
		}
	}
	return best;//空串找不到
}
//加载配置
bool load_options(){
	opt_loaded=true;
	auto r=load_json_from_file(OPT_FILE);
	if(!r){
		opt_writable=!fs::exists(OPT_FILE);
		config=json::object();
		return false;
	}
	config=*r;
	if(!config.is_object()){
		config=json::object();
		opt_writable=true;
		return false;
	}
	opt_writable=true;
	return true;
}
//保存配置
bool save_options(){
	if(!opt_writable) return false;
	return save_json_to_file(OPT_FILE,config);
}
//获取配置(存在->True,将key的value赋值到out_val)
std::optional<std::string> get_opt(const std::string &key){
	if(!opt_loaded) load_options();
	auto it=config.find(key);
	if(it==config.end()||!it->is_string()) return std::nullopt;
	return it->get<std::string>();
}
//设置配置options.json
std::expected<void,std::string> set_opt(const std::string &key,const std::string &val){
	if(!opt_loaded) load_options();
	if(!opt_writable) return std::unexpected(write_fail[lang]+permission_fail[lang]);
	json next=config;
	next[key]=val;
	if(!save_json_to_file(OPT_FILE,next)) return std::unexpected(options_fail[lang]+permission_fail[lang]);
	config=std::move(next);
	return {};
}
//版本配置路径
std::string ver_file_path(const std::string &ver){
	if(!remain(ver)) return "";
	else return GAME_DIR+"/"+ver+".json";
}
//加载版本配置
bool load_ver(const std::string &ver){
	if(!remain(ver)) return false;
	ver_loaded=true;
	auto r=load_json_from_file(ver_file_path(ver));
	if(!r){ver_config=json::object();return false;}
	ver_config=*r;
	if(!ver_config.is_object()) ver_config=json::object();
	return true;
}
//保存版本配置
std::expected<void,std::string> save_ver(const std::string &ver){
	if(!remain(ver)) return std::unexpected(ver_fail[lang]+ver);
	if(!save_json_to_file(ver_file_path(ver),ver_config)) return std::unexpected(write_fail[lang]+ver_file_path(ver));
	return {};
}
//读取版本配置(仅当前版本)
bool get_ver_opt(const std::string &key,std::string &out,const std::string &ver){
	if(!ver_loaded||!remain(ver)) return false;
	auto it=ver_config.find(key);
	if(it==ver_config.end()||!it->is_string()) return false;
	out=it->get<std::string>();
	return true;
}
//写入版本配置
std::expected<void,std::string> set_ver_opt(const std::string &key,const std::string &val,const std::string &ver){
	if(!remain(ver)) return std::unexpected(ver_fail[lang]+ver);
	json next=ver_config;
	next[key]=val;
	if(!save_json_to_file(ver_file_path(ver),next)) return std::unexpected(write_fail[lang]+ver_file_path(ver));
	ver_config=std::move(next);
	return {};
}
//删除版本独立配置项
std::expected<void,std::string> erase_ver_opt(const std::string &key,const std::string &ver){
	if(!remain(ver)) return std::unexpected(ver_fail[lang]+ver);
	json next=ver_config;
	next.erase(key);
	if(!save_json_to_file(ver_file_path(ver),next)) return std::unexpected(write_fail[lang]+ver_file_path(ver));
	ver_config=std::move(next);
	return {};
}
//输出设置项
std::optional<std::string> get_eff_opt(const std::string &key,const std::string &ver){
	if(remain(ver)){
		auto r=load_json_from_file(ver_file_path(ver));
		if(r&&r->is_object()){
			auto it=r->find(key);
			if(it!=r->end()&&it->is_string()){
				std::string s=it->get<std::string>();
				if(!s.empty()) return s;
			}
		}
	}
	return get_opt(key);
}
//命令解析
bool parse_line(const std::string &line,std::vector<std::string> &args){
	args.clear();
	std::string cur;
	bool in_quote=false;
	for(char ch:line){
		if(ch=='"') in_quote=!in_quote;
		else if(!in_quote&&std::isspace(static_cast<unsigned char>(ch))){
			if(!cur.empty()){
				args.push_back(cur);
				cur.clear();
			}
		}
		else cur+=ch;
	}
	if(!cur.empty()) args.push_back(cur);
	return !in_quote;
}
//内存优化
template<typename Fn>
static Fn farproc_cast(FARPROC fp){
	union {FARPROC src;Fn dst;} u{fp};
	return u.dst;
}
void mem_optimize(){
	BOOL isElevated=FALSE;
	HANDLE hToken=NULL;
	
	if(OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&hToken)){
		TOKEN_ELEVATION elevation{};
		DWORD cbSize=sizeof(elevation);
		if(GetTokenInformation(hToken,TokenElevation,&elevation,cbSize,&cbSize)) isElevated = elevation.TokenIsElevated;
		CloseHandle(hToken);
	}
	
	using PFN_SetSystemFileCacheSize=BOOL(WINAPI*)(SIZE_T,SIZE_T,DWORD);
	using PFN_EmptyWorkingSet=BOOL(WINAPI*)(HANDLE);
	
	BOOL didSetCache=FALSE;
	HMODULE hKernel=GetModuleHandleA("kernel32.dll");
	if(isElevated&&hKernel){
		FARPROC raw=GetProcAddress(hKernel,"SetSystemFileCacheSize");
		if(raw){
			auto pSetCache=farproc_cast<PFN_SetSystemFileCacheSize>(raw);
			if(pSetCache(0,0,0)) didSetCache=TRUE;
		}
	}
	if(!didSetCache){
		HMODULE hPsapi=LoadLibraryA("psapi.dll");
		if(hPsapi){
			FARPROC raw=GetProcAddress(hPsapi,"EmptyWorkingSet");
			if(raw){
				auto pEmptyWS=farproc_cast<PFN_EmptyWorkingSet>(raw);
				pEmptyWS(GetCurrentProcess());
			}
			FreeLibrary(hPsapi);
		}
	}
}
//memuse为auto时可用物理内存80%
std::string resolve_memuse_auto(){
	MEMORYSTATUSEX ms;
	ms.dwLength=sizeof(ms);
	if(!GlobalMemoryStatusEx(&ms)) return "4096M";//获取失败则回退到一个安全的默认值
	//目标内存=可用物理内存*0.8
	unsigned long long target_bytes=static_cast<unsigned long long>(ms.ullAvailPhys*0.8);
	unsigned long long target_mb=target_bytes/(1024*1024);
	//设置合理上下限，防止极端情况
	if(target_mb<512) target_mb=512;
	if(target_mb>32767) target_mb=32767;
	return std::to_string(target_mb)+"M";
}
//自动设置内存管理方式
std::string resolve_memmgr_auto(const std::string &memuse,const std::string &java_ver){
	//解析 memuse 到 MB
	long long mb=0;
	for(char c:memuse){
		if(c>='0'&&c<='9') mb=mb*10+(c-'0');
		else break;
	}
	if(!memuse.empty()&&(memuse.back()=='G'||memuse.back()=='g')) mb*=1024;
	//解析 java 主版本
	int jv=0;
	for(char c:java_ver) if(c>='0'&&c<='9') jv=jv*10+(c-'0');
	//内存 < 4G:G1 在小堆下开销更小
	if(mb<4096) return "g1";
	//内存足够,按 Java 版本选 ZGC
	if(jv>=21) return "gz";//Java 21+ 有分代 ZGC
	if(jv>=15) return "oz";//Java 15-20 只有非分代 ZGC
	return "g1";//Java < 15 或未知,只能用 G1
}
//根据当前配置生成默认JVM参数
std::vector<std::string> default_jvm_args(const std::string &memuse,const std::string &memmgr){
	std::vector<std::string> v;
	v.push_back("-Xms"+memuse);
	v.push_back("-Xmx"+memuse);
	v.push_back("-Dfile.encoding=UTF-8");
	if(memmgr=="g1"){
		v.push_back("-XX:+UseG1GC");
		v.push_back("-XX:+ParallelRefProcEnabled");
		v.push_back("-XX:MaxGCPauseMillis=200");
	}
	else if(memmgr=="oz") v.push_back("-XX:+UseZGC");
	else if(memmgr=="gz"){
		v.push_back("-XX:+UseZGC");
		v.push_back("-XX:+ZGenerational");
	}
	return v;
}
//把用户自定义参数和缺失的默认项合并
std::vector<std::string> merge_jvm_args(const std::string &custom,const std::string &memuse,const std::string &memmgr){
	std::vector<std::string> v=split_by_space(custom);
	bool has_xms=false,has_xmx=false,has_enc=false,has_gc=false;
	for(const auto &t:v){
		if(t.starts_with("-Xms")) has_xms=true;
		else if(t.starts_with("-Xmx")) has_xmx=true;
		else if(t.starts_with("-Dfile.encoding")) has_enc=true;
		else if(t=="-XX:+UseG1GC"||t=="-XX:+UseZGC"||t=="-XX:+UseSerialGC"||t=="-XX:+UseParallelGC"||t=="-XX:+UseConcMarkSweepGC") has_gc=true;
	}
	if(!has_xms) v.push_back("-Xms"+memuse);
	if(!has_xmx) v.push_back("-Xmx"+memuse);
	if(!has_enc) v.push_back("-Dfile.encoding=UTF-8");
	if(!has_gc){
		//用户没指定GC时,按memmgr补上默认GC及配套调优参数
		//跳过已单独补过的-Xms/-Xmx/-Dfile.encoding,只取GC相关
		for(const auto &d:default_jvm_args(memuse,memmgr)){
			if(d.starts_with("-Xms")||d.starts_with("-Xmx")||d.starts_with("-Dfile.encoding")) continue;
			v.push_back(d);
		}
	}
	return v;
}
//group:artifact:version[:classifier]->libraries相对路径
std::string lib_path(const std::string &name){
	std::string group,artifact,version,classifier;
	size_t p1=name.find(':');
	size_t p2=(p1!=std::string::npos)?name.find(':',p1+1):std::string::npos;
	size_t p3=(p2!=std::string::npos)?name.find(':',p2+1):std::string::npos;
	if(p1==std::string::npos||p2==std::string::npos) return "";
	group=name.substr(0,p1);
	artifact=name.substr(p1+1,p2-p1-1);
	if(p3==std::string::npos) version=name.substr(p2+1);
	else{ version=name.substr(p2+1,p3-p2-1); classifier=name.substr(p3+1); }
	std::string gpath=group;
	for(char &c:gpath) if(c=='.') c='/';
	std::string file=artifact+"-"+version;
	if(!classifier.empty()) file+="-"+classifier;
	return gpath+"/"+artifact+"/"+version+"/"+file+".jar";
}
// 规则匹配(简化:只看os.name)
bool rule_allowed(const json &rules){
	bool allowed=false;
	for(auto &r:rules){
		std::string action=r.value("action","");
		bool os_ok=true;
		if(r.contains("os")){
			std::string os=r["os"].value("name","");
			if(!os.empty()&&os!="windows") os_ok=false;
		}
		if(os_ok){
			if(action=="allow") allowed=true;
			else if(action=="disallow") allowed=false;
		}
	}
	return allowed;
}
// 占位符替换
std::string replace_vars(const std::string &s,const std::string &ver,const std::string &game_dir,const std::string &natives,const std::string &cp,const std::string &asset_index){
	std::string r=s;
	auto rep=[&](const std::string &k,const std::string &v){
		size_t p;
		while((p=r.find(k))!=std::string::npos) r.replace(p,k.size(),v);
	};
	rep("${version_name}",ver);
	rep("${game_directory}",game_dir);
	rep("${assets_root}",game_dir+"/assets");
	rep("${assets_index_name}",asset_index);
	rep("${natives_directory}",natives);
	rep("${classpath}",cp);
	rep("${launcher_name}","AgCl");
	rep("${launcher_version}","1.0");
	rep("${auth_player_name}","AgClPlayer");
	rep("${auth_uuid}","00000000000000000000000000000000");
	rep("${auth_access_token}","0");
	rep("${user_type}","legacy");
	rep("${version_type}",ver);
	return r;
}
//解压zip到目录(仅dll,用于natives)
std::string ps_quote(const std::string &s){
	std::string r="'";
	for(char c:s){if(c=='\'') r+="''"; else r+=c;}
	return r+"'";
}
void extract_natives(const std::string &zip_path,const std::string &dest){
	std::wstring cmd=L"powershell -NoProfile -Command \"Expand-Archive -LiteralPath "+utf8_to_wstring(ps_quote(zip_path))+L" -DestinationPath "+utf8_to_wstring(ps_quote(dest))+L" -Force\"";
	STARTUPINFOW si{sizeof(si)};
	si.dwFlags=STARTF_USESHOWWINDOW;
	si.wShowWindow=SW_HIDE;
	PROCESS_INFORMATION pi{};
	std::vector<wchar_t> buf(cmd.begin(),cmd.end()); buf.push_back(0);
	if(!CreateProcessW(nullptr,buf.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi)){
		spr(native_unzip_fail[lang]+zip_path);
		return;
	}
	WaitForSingleObject(pi.hProcess,30000);
	DWORD code=1;
	GetExitCodeProcess(pi.hProcess,&code);
	CloseHandle(pi.hProcess);
	CloseHandle(pi.hThread);
	if(code!=0) spr(native_unzip_fail[lang]+zip_path);
}
//把version json的arguments.jvm/game数组展开到out
void collect_args(const json &arr,std::vector<std::string> &out,const std::string &ver,const std::string &game_dir,const std::string &natives,const std::string &cp,const std::string &asset_index){
	for(auto &x:arr){
		if(x.is_string()) out.push_back(replace_vars(x.get<std::string>(),ver,game_dir,natives,cp,asset_index));
		else if(x.is_object()&&x.contains("value")){
			auto &v=x["value"];
			if(v.is_string()) out.push_back(replace_vars(v.get<std::string>(),ver,game_dir,natives,cp,asset_index));
			else if(v.is_array()) for(auto &y:v) if(y.is_string()) out.push_back(replace_vars(y.get<std::string>(),ver,game_dir,natives,cp,asset_index));
		}
	}
}
//启动后最大化/最小化窗口
struct WinFindCtx{
	std::wstring title_part;
	std::wstring cls_part;
	HWND found=nullptr;
};
BOOL CALLBACK find_game_window_proc(HWND hwnd,LPARAM lp){
	auto *ctx=reinterpret_cast<WinFindCtx*>(lp);
	wchar_t title[256]={},cls[128]={};
	GetWindowTextW(hwnd,title,256);
	GetClassNameW(hwnd,cls,128);
	if(wcsstr(title,ctx->title_part.c_str())||wcsstr(cls,ctx->cls_part.c_str())){
		if(IsWindowVisible(hwnd)&&GetWindow(hwnd,GW_OWNER)==nullptr){
			ctx->found=hwnd;
			return FALSE;
		}
	}
	return TRUE;
}
DWORD WINAPI window_ctl_thread(LPVOID lp){
	int flag=reinterpret_cast<std::intptr_t>(lp);
	for(int i=0;i<60;i++){
		WinFindCtx ctx;
		ctx.title_part=L"Minecraft";
		ctx.cls_part=L"GLFW30";
		EnumWindows(find_game_window_proc,reinterpret_cast<LPARAM>(&ctx));
		if(!ctx.found){
			ctx.cls_part=L"LWJGL";
			EnumWindows(find_game_window_proc,reinterpret_cast<LPARAM>(&ctx));
		}
		if(ctx.found){
			ShowWindow(ctx.found,flag);
			break;
		}
		Sleep(500);
	}
	return 0;
}
//启动脚本
void launch(const std::string &ver){
	//1.路径
	std::string mc_dir=".minecraft";
	std::string ver_dir=mc_dir+"/versions/"+ver;
	std::string json_path=ver_dir+"/"+ver+".json";
	std::ifstream fin(json_path);
	if(!fin.is_open()){
		spr(launch_json_miss[lang]+json_path);
		return;
	}
	json mcv;
	try{fin>>mcv;}catch(json::exception&){spr(launch_json_fail);return;}
	//2.是否隔离
	std::string game_dir=(get_eff_opt("verdiv",ver).value_or("")=="1")?ver_dir:mc_dir;
	//3.选java
	std::string java_exe=select_java(ver);
	if(java_exe.empty()){
		spr(launch_java_pre[lang]+ver+launch_java_mid[lang]+std::to_string(get_required_java(ver))+launch_java_suf[lang]);
		return;
	}
	//4.natives目录
	std::string natives_dir=ver_dir+"/natives";
	std::error_code ec;
	fs::create_directories(natives_dir,ec);
	if(ec){
		spr(native_create_fail[lang]+natives_dir);
		return;
	}
	//5.拼classpath+解压natives
	std::string cp;
	std::string asset_index;
	if(mcv.contains("assetIndex")&&mcv["assetIndex"].is_object()) asset_index=mcv["assetIndex"].value("id","");
	if(!mcv.contains("libraries")||!mcv["libraries"].is_array()){
		spr(launch_no_libs);
		return;
	}
	std::vector<std::string> missing_libs;
	for(auto &lib:mcv["libraries"]){
		if(!lib.is_object()) continue;
		if(lib.contains("rules")&&!rule_allowed(lib["rules"])) continue;
		std::string name=lib.value("name","");
		if(name.empty()) continue;
		bool is_native=lib.contains("natives")&&lib["natives"].is_object();
		if(is_native){
			std::string classifier=lib["natives"].value("windows","");
			if(classifier.empty()) continue;
			std::string full_name=name;
			full_name+=":"+classifier;
			std::string np=lib_path(full_name);
			if(np.empty()) continue;
			extract_natives(mc_dir+"/libraries/"+np,natives_dir);
		}
		else{
			std::string path=lib_path(name);
			if(path.empty()) continue;
			std::string abs=mc_dir+"/libraries/"+path;
			if(!fs::is_regular_file(abs,ec)){
				missing_libs.push_back(path);
				continue;
			}
			cp+=(cp.empty()?"":";")+abs;
		}
	}
	if(!missing_libs.empty()){
		spr(launch_miss_libs_pre[lang]+std::to_string(missing_libs.size())+launch_miss_libs_suf[lang]);
		for(size_t i=0;i<missing_libs.size()&&i<5;i++) spr("  "+missing_libs[i]);
		if(missing_libs.size()>5) spr("...");
	}
	//加游戏jar
	std::string jar=mcv.value("jar","");
	if(jar.empty()) jar=ver;
	cp+=";"+ver_dir+"/"+jar+".jar";
	//6.JVM参数游戏参数
	std::vector<std::string> jvm;
	std::vector<std::string> game;
	//从配置读memuse/memmgr/args
	std::string memuse=get_eff_opt("memuse",ver).value_or("");
	std::string memmgr=get_eff_opt("memmgr",ver).value_or("");
	std::string args_raw=get_eff_opt("args",ver).value_or("");
	if(memuse=="auto"||memuse.empty()) memuse=resolve_memuse_auto();
	if(memmgr=="auto"||memmgr.empty()){
		std::string jver;
		auto it=std::ranges::find_if(java_data["list"],[&](const json &item){return item.value("path","")==java_exe;});
		if(it!=java_data["list"].end()) jver=it->value("version","");
		memmgr=resolve_memmgr_auto(memuse,jver);
	}
	if(args_raw.empty()) args_raw="d";
	if(args_raw=="d") jvm=default_jvm_args(memuse,memmgr);
	else jvm=merge_jvm_args(args_raw,memuse,memmgr);
	//从版本json取arguments
	if(mcv.contains("arguments")&&mcv["arguments"].is_object()){
		auto &a=mcv["arguments"];
		if(a.contains("jvm")&&a["jvm"].is_array()) collect_args(a["jvm"],jvm,ver,game_dir,natives_dir,cp,asset_index);
		if(a.contains("game")&&a["game"].is_array()) collect_args(a["game"],game,ver,game_dir,natives_dir,cp,asset_index);
	}
	else if(mcv.contains("minecraftArguments")){
		std::string ma=mcv["minecraftArguments"].get<std::string>();
		std::vector<std::string> toks=split_by_space(ma);
		for(auto &t:toks) game.push_back(replace_vars(t,ver,game_dir,natives_dir,cp,asset_index));
	}
	//7.窗口尺寸
	std::string winsz=get_eff_opt("winsz",ver).value_or("");
	if(winsz=="f"||winsz=="F") game.push_back("--fullscreen");
	else if(winsz=="M"||winsz=="m"){
		int flag=(winsz=="M")?SW_MAXIMIZE:SW_MINIMIZE;
		HANDLE h=CreateThread(nullptr,0,window_ctl_thread,reinterpret_cast<LPVOID>(static_cast<std::intptr_t>(flag)),0,nullptr);
		if(h) CloseHandle(h);
	}
	else if(winsz.contains('x')){
		size_t p=winsz.find('x');
		if(p>0&&p+1<winsz.size()){
			game.push_back("--width");
			game.push_back(winsz.substr(0,p));
			game.push_back("--height");
			game.push_back(winsz.substr(p+1));
		}
	}
	//8.memopt
	std::string memopt=get_eff_opt("memopt",ver).value_or("");
	if(memopt=="1") mem_optimize();
	//9.拼完整命令行
	std::vector<std::string> cmd;
	cmd.push_back(java_exe);
	for(auto &s:jvm) if(!s.empty()) cmd.push_back(s);
	cmd.push_back("-cp");
	cmd.push_back(cp);
	std::string main_class=mcv.value("mainClass","");
	if(main_class.empty()){
		spr(launch_no_main);
		return;
	}
	cmd.push_back(main_class);
	for(auto &s:game) if(!s.empty()) cmd.push_back(s);
	//10.CreateProcessW
	std::wstring wcmd;
	for(size_t i=0;i<cmd.size();i++){
		if(i) wcmd+=L' ';
		wcmd+=L"\""+utf8_to_wstring(cmd[i])+L"\"";
	}
	//用CREATE_NEW_CONSOLE让游戏有独立控制台;或CREATE_NO_WINDOW让游戏无控制台
	DWORD flags=CREATE_NEW_CONSOLE;
	std::wstring wgame_dir=utf8_to_wstring(game_dir);
	STARTUPINFOW si;
	ZeroMemory(&si,sizeof(si));
	si.cb=sizeof(si);
	PROCESS_INFORMATION pi;
	std::vector<wchar_t> buf(wcmd.begin(),wcmd.end()); buf.push_back(0);
	BOOL ok=CreateProcessW(nullptr,buf.data(),nullptr,nullptr,FALSE,flags,nullptr,wgame_dir.c_str(),&si,&pi);
	if(!ok){
		spr(launch_fail_pre[lang]+std::to_string(GetLastError()));
		return;
	}
	//设置优先级
	std::string thread=get_eff_opt("thread",ver).value_or("");
	DWORD prio=NORMAL_PRIORITY_CLASS;
	if(thread=="1") prio=IDLE_PRIORITY_CLASS;
	else if(thread=="2") prio=BELOW_NORMAL_PRIORITY_CLASS;
	else if(thread=="4") prio=ABOVE_NORMAL_PRIORITY_CLASS;
	else if(thread=="5") prio=HIGH_PRIORITY_CLASS;
	SetPriorityClass(pi.hProcess,prio);
	CloseHandle(pi.hProcess);
	CloseHandle(pi.hThread);
	spr(launch_ok);
}
std::string stcvt(std::string s){
	for(char &c:s) c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	return s;
}
//主命令编号,加命令时这里和下面的switch要同步改
short stmain(const std::string &s){
	std::string t=stcvt(s);
	if(t=="help") return -1;
	if(t=="q") return -2;
	if(t=="show") return -3;
	if(t=="dir") return -4;
	if(t=="set") return 1;
	if(t=="java") return 2;
	if(t=="game") return 3;
	if(t=="github") return 32767;
	if(t=="uninst"||t=="uninstall") return -32768;
	return 0;
}
void setpr(const std::string &key,const std::string &ver){
	auto val=get_eff_opt(key,ver);
	if(val) spr(key+" = "+*val);
	else spr(key+": "+unknown_set[lang]);
	return;
}
//set界面编号
short stset(const std::string &s){
	short tmp=stmain(s);
	if(tmp<=0) return tmp;
	std::string t=stcvt(s);
	if(t=="verdiv") return 1;
	if(t=="thread") return 2;
	if(t=="winsz") return 3;
	if(t=="fileck") return 4;
	if(t=="memuse") return 5;
	if(t=="memmgr") return 6;
	if(t=="memopt") return 7;
	if(t=="args") return 8;
	return 0;
}
//版本管理界面编号:先查stset,再查del/rename
short stver(const std::string &s){
	short tmp=stset(s);
	if(tmp!=0) return tmp;
	std::string t=stcvt(s);
	if(t=="del") return 11;
	if(t=="rename") return 12;
	if(t=="launch") return 13;
	return 0;
}
//Java管理编号
short stjava(const std::string &s){
	short tmp=stmain(s);
	if(tmp<=0) return tmp;
	std::string t=stcvt(s);
	if(t=="srch") return 1;
	if(t=="rm") return 2;
	if(t=="add") return 3;
	if(t=="use") return 4;
	return 0;
}
//设置并提示结果
void set_save(const std::string &key,const std::string &val,const std::string &ver){
	auto r=remain(ver)?set_ver_opt(key,val,ver):set_opt(key,val);
	if(r) spr(save_ok);
	else spr(save_fail[lang]+r.error());
}
//进入子界面
void submode(const std::string &run,const std::vector<std::string> &args,std::function<bool(const std::vector<std::string>&)> handler){
	if(args.size()==1){
		while(true){
			std::string subline;
			if(!ipt(subline,run)){
				spr(byebye);
				exit(0);
			}
			std::vector<std::string> subin;
			if(!parse_line(subline,subin)){
				spr(quote_error);
				continue;
			}
			if(subin.empty()) continue;
			if(handler(subin)) break;
		}
	}
	else{
		std::vector<std::string> rest(args.begin()+1,args.end());
		if(handler(rest)) spr(waste);
	}
}
//set操作(True退出)
bool doset(const std::vector<std::string> &args,const std::string &ver){
	if(args.empty()) return false;
	short cmd=stset(stcvt(args[0]));
	if(args.size()==1&&cmd>0){
		if(!remain(ver)) spr(missing_par);
		else{
			auto r=erase_ver_opt(stcvt(args[0]),ver);
			if(r) spr(save_ok);
			else spr(save_fail[lang]+r.error());
		}
		return false;
	}
	bool will_exit=false;
	std::string key="",val="";
	switch(cmd){
		default:spr(args[0]+": "+unknown_set[lang]);break;
		case -1:spr(help_1);break;//help
		case -2:{//q
			spr((ver==""?back_main:back_game));
			will_exit=true;
			break;
		}
		case -3:{//show
			if(args.size()==1){
				setpr("verdiv",ver);
				setpr("thread",ver);
				setpr("winsz",ver);
				setpr("fileck",ver);
				setpr("memuse",ver);
				setpr("memmgr",ver);
				setpr("memopt",ver);
				setpr("args",ver);
			}
			else{
				size_t end_point=args.size()-1;
				for(size_t i=1;i<=end_point;i++) setpr(stcvt(args[i]),ver);
			}
			break;
		}
		case -4:{//dir
			if(ver==""){
				if(args.size()>1) spr(too_many_par);
				else if(!dir(DIR+"/"+CONF_DIR)) spr(dir_fail);
			}
			else{
				std::string verdiv=get_eff_opt("verdiv",ver).value_or("");
				std::string base=(verdiv=="1")?(DIR+"/.minecraft/versions/"+ver):(DIR+"/.minecraft");
				if(args.size()==1){if(!dir(base)) spr(dir_fail);}
				else if(args.size()==2){
					std::string t=stcvt(args[1]);
					if(t=="m"||t=="mod"||t=="mods") base+="/mods";
					else if(t=="r"||t=="res"||t=="resource"||t=="resourcepack"||t=="resourcepacks") base+="/resourcepacks";
					else if(t=="w"||t=="world"||t=="worlds"||t=="save"||t=="saves") base+="/saves";
					else if(t=="s"||t=="shader"||t=="shaders") base+="/shaders";
					else{spr(error_par);break;}
					std::error_code ec;
					fs::create_directories(base,ec);
					if(!dir(base)) spr(dir_fail);
				}
				else spr(too_many_par);
			}
			break;
		}
		case 1:case 4:case 7:{//verdiv,fileck,memopt
			if(args.size()==2){
				if(args[1].size()==1&&(args[1][0]=='0'||args[1][0]=='1')){
					key=stcvt(args[0]);
					val=args[1];
				}
				else spr(error_par);
			}
			else spr(too_many_par);
			break;
		}
		case 2:{//thread
			if(args.size()==2){
				if(args[1].size()==1&&args[1][0]>='1'&&args[1][0]<='5'){
					key="thread";
					val=args[1];
				}
				else spr(error_par);
			}
			else spr(too_many_par);
			break;
		}
		case 3:{//winsz
			//调整Minecraft窗口大小
			//m最小,M最大,F/f全屏,D/d默认,123x123自定义
			if(args.size()==2){
				const std::string *report=nullptr;
				if(args[1].size()==1){//单字母
					switch(args[1][0]){
						default:report=error_par;break;
						case 'm':val="m";break;
						case 'M':val="M";break;
						case 'F':case 'f':val="F";break;
						case 'D':case 'd':val="d";break;
					}
				}
				else{//数字x数字
					//检查是否合法
					int locatex=-1,strsize=int(args[1].size()),locate1=-1,locate2=-1;
					if(strsize>11) report=error_par;
					else{
						for(int i=0;i<strsize;i++){//确保只有数字和x
							char tmp=args[1][i];
							if(tmp=='x'||tmp=='X'){
								if(locatex!=-1){
									report=too_many_x;
									break;
								}
								else locatex=i;
							}
							else if(isdigit(static_cast<unsigned char>(tmp))){
								if(locatex==-1){
									if(locate1==-1) locate1=i;
								}
								else if(locate2==-1) locate2=i;
							}
							else{
								report=error_par;
								break;
							}
						}
					}
					if(!report&&(locatex==-1||locate1==-1||locate2==-1)) report=error_par;
					else if(!report&&(args[1][locate1]=='0'||args[1][locate2]=='0')) report=leading_zero;
					else if(!report){//拆分
						int winx=0,winy=0,scrx=GetSystemMetrics(SM_CXSCREEN),scry=GetSystemMetrics(SM_CYSCREEN);
						std::from_chars(args[1].data()+locate1,args[1].data()+locatex,winx);
						std::from_chars(args[1].data()+locate2,args[1].data()+strsize,winy);
						if(winx>32767||winy>32767) report=too_large_num;
						else{
							if(winx>scrx||winy>scry) report=out_of_scr;
							val=args[1];//警告但保存
							val[locatex]='x';
						}
					}
				}
				if(report) spr(report);
				if(!report||!val.empty()) key="winsz";//警告但保存了val也会传入设置
			}
			else spr(too_many_par);
			break;
		}
		case 5:{//memuse
			if(args.size()==2){
				int strsize=int(args[1].size());
				if(strsize==1){
					if(args[1][0]=='a'||args[1][0]=='A'){
						key="memuse";
						val="auto";
					}
					else spr(error_par);
				}
				else if(strsize>10) spr(error_par);
				else if(args[1][strsize-1]=='m'||args[1][strsize-1]=='M'||args[1][strsize-1]=='g'||args[1][strsize-1]=='G'){
					char tmp=args[1][strsize-1];
					if(tmp=='m') tmp='M';
					if(tmp=='g') tmp='G';
					int lim=(tmp=='G')?32:32767;
					std::string output=args[1];
					output[strsize-1]=tmp;
					bool validpar=true;
					int num=args[1][0]-'0';
					if(num<0||num>9){
						spr(error_par);
						validpar=false;
					}
					else if(num==0){
						spr(leading_zero);
						validpar=false;
					}
					if(validpar) for(int i=1;i<strsize-1;i++){
						if(!isdigit(static_cast<unsigned char>(args[1][i]))){
							validpar=false;
							break;
						}
						num*=10;
						num+=args[1][i]-'0';
					}
					if(validpar){
						if(num>lim){
							validpar=false;
							spr(too_large_num);
						}
						else{
							key="memuse";
							val=output;
						}
					}
				}
				else spr(error_par);
			}
			else spr(too_many_par);
			break;
		}
		case 6:{//memmgr
			if(args.size()==2){
				std::string tmp=args[1];
				if(tmp.empty()){spr(error_par);break;}
				for(char &c:tmp) c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
				if(tmp=="a"||tmp=="auto"){
					key="memmgr";
					val="auto";
					tmp="";
				}
				else if(tmp=="g1"||tmp=="oz"||tmp=="gz"){
					key="memmgr";
					val=tmp;
					tmp="";
				}
				if(!tmp.empty()) spr(error_par);
			}
			else spr(too_many_par);
			break;
		}
		case 8:{//args
			std::string joined;
			for(size_t i=1;i<args.size();i++){
				if(i>1) joined+=' ';
				joined+=args[i];
			}
			if(joined=="d"||joined=="D"){
				key="args";
				val="d";
			}
			else if(joined.contains('\n')||joined.contains('\r')) spr(error_par);
			else{
				key="args";
				val=joined;
			}
			break;
		}
	}
	if(!key.empty()) set_save(key,val,ver);
	return will_exit;
}
//版本管理操作(true退出)
bool dover(const std::string &ver,const std::vector<std::string> &args){
	if(args.empty()) return false;
	bool will_exit=false;
	switch(stver(args[0])){
		default:spr(args[0]+": "+unknown_ver[lang]);break;
		case -1:spr(help_ver);break;
		case -2:case -3:case -4:case 1:case 2:case 3:case 4:case 5:case 6:case 7:case 8:will_exit=doset(args,ver);break;
		case 11:{//del
			if(args.size()!=1){
				spr(too_many_par);
				break;
			}
			spr(del_con[lang]+GAMES[lang]+ver+del_firm[lang]);
			std::string ans;
			if(!ipt(ans,"")){
				spr(byebye);
				exit0();
			}
			if(ans=="y"||ans=="Y"){
				std::error_code ec;
				fs::remove_all(".minecraft/versions/"+ver,ec);
				if(ec){
					spr(save_fail);
					break;
				}
				fs::remove(GAME_DIR+"/"+ver+".json",ec);
				games=scan_games();
				spr(DEL[lang]+GAMES[lang]+": "+ver);
				will_exit=true;
			}
			else spr(del_cancel);
			break;
		}
		case 12:{//rename
			if(args.size()!=2){
				spr(error_par);
				break;
			}
			std::string oldname=ver;
			std::string newname=args[1];
			if(newname.empty()||newname.find('/')!=std::string::npos||newname.find('\\')!=std::string::npos){
				spr(error_par);
				break;
			}
			std::error_code ec;
			if(fs::exists(".minecraft/versions/"+newname,ec)){
				spr(rename_exists);
				break;
			}
			//重命名目录
			fs::rename(".minecraft/versions/"+oldname,".minecraft/versions/"+newname,ec);
			if(ec){
				spr(save_fail);
				break;
			}
			//重命名目录内的jar和json
			fs::rename(".minecraft/versions/"+newname+"/"+oldname+".jar",".minecraft/versions/"+newname+"/"+newname+".jar",ec);
			fs::rename(".minecraft/versions/"+newname+"/"+oldname+".json",".minecraft/versions/"+newname+"/"+newname+".json",ec);
			//更新json的id字段,否则启动时版本号对不上
			try{
				std::string jpath=".minecraft/versions/"+newname+"/"+newname+".json";
				std::ifstream fin(jpath);
				if(fin.is_open()){
					json j;
					fin>>j;
					fin.close();
					j["id"]=newname;
					std::ofstream fout(jpath);
					fout<<j.dump(4);
				}
			}catch(json::exception&){}
			//重命名options.d里的配置
			if(fs::exists(GAME_DIR+"/"+oldname+".json",ec)) fs::rename(GAME_DIR+"/"+oldname+".json",GAME_DIR+"/"+newname+".json",ec);
			games=scan_games();
			spr(rename_ok);
			will_exit=true;
			break;
		}
		case 13:launch(ver);break;
	}
	return will_exit;
}
//游戏操作
bool dogame(const std::vector<std::string> &args){
	if(args.empty()) return false;
	bool will_exit=false;
	std::string t=stcvt(args[0]);
	if(args[0][0]=='/'){
		//合法审查
		std::string pattern=args[0].substr(1);
		const std::string ILLEGAL="\\/<>:\"|";
		if(pattern.contains('*')||pattern.contains('?')){
			if(pattern.find_first_of(ILLEGAL)!=std::string::npos){spr(error_name);return false;}
			//匹配版本
			std::vector<std::string> matched;
			for(auto &g:games) if(wildcard_match(pattern,g.name)) matched.push_back(g.name);
			if(matched.empty()) spr(game_invalid);
			else if(matched.size()==1){
				std::string ver=matched[0];
				load_ver(ver);
				submode("ver "+ver,args,[&](const std::vector<std::string> &a){return dover(ver,a);});
				ver_config=json::object();
				ver_loaded=false;
			}
			else{
				spr(MATCH_MANY);
				for(auto &name:matched) spr("	"+name);
				spr(MORE_EXACTLY);
			}
		}
		else{
			std::string ver;
			if(args[0].find_first_of(ILLEGAL,1)!=std::string::npos) ver="";
			else ver=args[0].substr(1);
			if(!remain(ver)||ver[0]=='.') spr(error_name);
			else{
				load_ver(ver);
				submode("ver "+ver,args,[&](const std::vector<std::string> &a){return dover(ver,a);});
				ver_config=json::object();
				ver_loaded=false;
			}
		}
	}
	else if(t=="show"){
		games=scan_games();
		if(games.empty()){
			spr(game_empty);
			return false;
		}
		for(size_t i=0;i<games.size();i++) spr(games[i].name+" ("+VER[lang]+": "+games[i].ver+')');
	}
	else if(t=="help") spr(help_3);
	else if(t=="q"){spr(back_main);will_exit=true;}
	else if(t=="dir"){if(!dir(DIR+"/.minecraft")) spr(dir_fail);}
	else spr(args[0]+": "+unknown_game[lang]);
	return will_exit;
}
bool dojava(const std::vector<std::string> &args){//更正-6~10
	if(args.empty()) return false;
	if(!java_data.contains("list")||!java_data["list"].is_array()){
		spr(java_fail);
		return false;
	}
	auto &list=java_data["list"];
	bool will_exit=false;
	switch(stjava(args[0])){
		default:spr(args[0]+": "+unknown_java[lang]);break;
		case -1:spr(help_2);break;//help
		case -2:{
			spr(back_main);
			will_exit=true;
			break;
		}
		case -3:{//列出java
			if(list.empty()) spr(java_empty);
			else{
				std::string use=java_data.value("use","auto");
				for(size_t i=0;i<list.size();i++){
					std::string p=list[i].value("path","");
					std::string v=list[i].value("version","");
					spr(std::to_string(i)+": Java "+(v.empty()?"?":v)+((use==p)?" [#] ":" ")+p);
				}
			}
			break;
		}
		case -4:{
			spr(java_dir);
			break;
		}
		case 1:{//搜索java
			SyncResult r;
			if(!sync_java(r,false)) spr(java_fail);
			else{
				bool d=r.added+r.removed;
				if(d&&!save_java()) spr(save_fail);
				else{
					if(!d) spr(java_same);
					else{
						if(r.added) spr(ADD[lang]+std::to_string(r.added)+_JAVA[lang]);
						if(r.removed) spr(DEL[lang]+INVALID[lang]+std::to_string(r.removed)+_JAVA[lang]);
					}
				}
			}
			break;
		}
		case 2:{//移除java
			if(args.size()!=2) spr(args.size()<2?missing_par:too_many_par);
			else{
				int idx=-1;
				if(!parse_index(args[1],idx,(int)list.size())) spr(error_par);
				else{
					std::string p=list[idx].value("path","");
					spr(java_rmv_con[lang]+p+del_firm[lang]);
					std::string ans;
					if(!ipt(ans,"")){
						spr(byebye);
						exit(0);
					}
					if(ans=="y"||ans=="Y"){
						list.erase(list.begin()+idx);
						//删的是use指向的,重置为auto
						if(java_data.value("use","auto")==p) java_data["use"]="auto";
						if(save_java()) spr(save_ok);
						else spr(save_fail);
					}
					else spr(del_cancel);
				}
			}
			break;
		}
		case 3:{//添加java
			if(args.size()!=2) spr(args.size()<2?missing_par:too_many_par);
			else{
				std::vector<std::string> expanded=expand_wildcard_path(args[1]);
				if(expanded.empty()){spr(java_invalid);break;}
				int added=0;
				for(const auto &raw:expanded){
					std::string p=raw;
					//传目录时自动补bin\java.exe
					if(fs::is_directory(p)){
						if(fs::is_regular_file(p+"/bin/java.exe")) p+="/bin/java.exe";
						else if(fs::is_regular_file(p+"/java.exe")) p+="/java.exe";
						else continue;//目录里没有java.exe,跳过
					}
					std::string ver;
					if(!check_java_runs(p,ver)) continue;//不是有效java,跳过
					bool exists=std::ranges::any_of(list,[&](const json &item){
						return item.value("path","")==p;
					});
					if(exists) continue;
					json entry=json::object();
					entry["path"]=p;
					entry["version"]=ver;
					entry["arch"]="";
					list.push_back(entry);
					added++;
				}
				if(added){
					if(save_java()) spr(ADD[lang]+std::to_string(added)+_JAVA[lang]);
					else spr(save_fail);
				}
				else spr(java_invalid);
			}
			break;
		}
		case 4:{//use
			if(args.size()!=2) spr(args.size()<2?missing_par:too_many_par);
			else{
				std::string tmp=args[1];
				for(char &c:tmp) c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
				if(tmp=="a"||tmp=="auto"){
					java_data["use"]="auto";
					if(save_java()) spr(java_use_auto);
					else spr(save_fail);
				}
				else{
					int idx=-1;
					if(!parse_index(args[1],idx,(int)list.size())) spr(error_par);
					else{
						java_data["use"]=list[idx].value("path","");
						if(save_java()) spr(java_use_ok);
						else spr(save_fail);
					}
				}
			}
			break;
		}
	}
	return will_exit;
}
//卸载
void uninst(){
	spr(uninst_confirm);
	std::string tmp;
	if(!ipt(tmp,"")){spr(byebye);exit(0);}
	if(tmp!="Y"&&tmp!="y"){spr(uninst_cancel);return;}
	spr(uninst_deldata);
	if(!ipt(tmp,"")){spr(byebye);exit(0);}
	fputs((uninst_fake[lang]+" .agcl ...").c_str(),stdout);
	fflush(stdout);
	Sleep(500);
	spr("OK");
	Sleep(300);
	if(tmp=="y"||tmp=="Y"){
		fputs((uninst_fake[lang]+" .minecraft ...").c_str(),stdout);
		fflush(stdout);
		Sleep(1000);
		spr("OK");
	}
	Sleep(800);
	if(!web(RICKROLL)) spr(uninst_fail[lang]+web_fail[lang]+RICKROLL);
	spr(uninst_trick);
	return;
}
//
//
//
//----------主函数----------
int main(){
	SetConsoleOutputCP(CP_UTF8);
	SetConsoleCP(CP_UTF8);
	spr(init_start);
	if(!init()) exit0();
	spr(init_ok);
	spr(game_start);
	games=scan_games();
	if(games.empty()) spr(game_empty);
	else spr(game_ok);
	spr(java_start);
	load_options();
	load_java();
	SyncResult jr;
	if(!sync_java(jr,true)) spr(java_fail);
	else{
		spr(java_ok);
		unsigned short more=jr.added,less=jr.removed;
		if(less) spr(CLEAN[lang]+std::to_string(less)+_JAVA[lang]+" ("+INVALID[lang]+')');
		if(more) spr(NEW[lang]+std::to_string(more)+_JAVA[lang]);
		if(less+more==0) spr(java_same);
		if(more+less&&!save_java()) spr(save_fail);
	}
	spr(welcome_text);
	while(true){
		std::string line;
		if(!ipt(line,"")){
			spr(byebye);
			return 0;
		}
		std::vector<std::string> in;
		if(!parse_line(line,in)){
			spr(quote_error);
			continue;
		}
		if(in.empty()) continue;
		
		switch(stmain(in[0])){
			default:spr(in[0]+": "+unknown_cmd[lang]);break;
			case -1:spr(help_0);break;
			case -2:{spr(byebye);return 0;}
			case -3:{spr(main_show);break;}
			case -4:if(!dir(DIR)){spr(dir_fail);}break;
			case 1:submode("set",in,[](const std::vector<std::string> &a){return doset(a,"");});break;
			case 2:submode("java",in,[](const std::vector<std::string> &a){return dojava(a);});break;
			case 3:submode("game",in,[](const std::vector<std::string> &a){return dogame(a);});break;
			case 32767:if(!web(GITHUB)){spr(web_fail[lang]+GITHUB);}break;
			case -32768:uninst();break;
		}
	}
	return 0;
}
