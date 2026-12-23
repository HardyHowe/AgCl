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
#ifndef KEY_WOW64_64KEY//MinGW兼容
#define KEY_WOW64_64KEY 0x0100
#endif
#ifndef KEY_WOW64_32KEY
#define KEY_WOW64_32KEY 0x0200
#endif//TOKEN_ELEVATION
#ifndef TokenElevation
#define TokenElevation ((TOKEN_INFORMATION_CLASS)20)
#endif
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
#include<filesystem>//文件系统
namespace fs=std::filesystem;
#include<algorithm>//std::sort,std::ranges::sort
#include<functional>//函数调用
#include<map>//std::map
#include<climits>//INT_MAX, ParseIndex 用
#include<cstdint>//std::intptr_t, WindowCtlThread里cast
#include<ranges>//std::views::split,std::ranges::empty
#include<iterator>//std::prev, std::ranges::find_if
#include<psapi.h>
#include<set>
#include<json.hpp>//JSON
using json=nlohmann::json;
#include<variable.h>//一堆全局变量
//Http(s)等
#ifndef CPPHTTPLIB_OPENSSL_SUPPORT
#define CPPHTTPLIB_OPENSSL_SUPPORT
#endif
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#include<httplib.h>//httplib v0.22.0
#include<cacert.pem.h>//CA
#pragma GCC diagnostic pop
//pystring
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-variable"
#define PYSTRING_HEADER_ONLY 1
#include<pystring/pystring.h>
#pragma GCC diagnostic pop

//解析URL成 scheme/host/port/path, httplib::Client需要分开传
struct URL_PARTS{
	std::string scheme,host,path;
	int port;
};
URL_PARTS ParseUrl(const std::string &url){
	URL_PARTS r{"http","","/",80};
	size_t p=url.find("://");
	size_t idx=0;
	if(p!=std::string::npos){
		r.scheme=url.substr(0,p);
		idx=p+3;
	}
	if(r.scheme=="https") r.port=443;
	size_t slash=url.find('/',idx);
	std::string host_port=(slash==std::string::npos)?url.substr(idx):url.substr(idx,slash-idx);
	r.path=(slash==std::string::npos)?"/":url.substr(slash);
	size_t colon=host_port.find(':');
	if(colon!=std::string::npos){
		r.host=host_port.substr(0,colon);
		try{r.port=std::stoi(host_port.substr(colon+1));}catch(...){}
	}
	else r.host=host_port;
	return r;
}
//发HTTPS GET,失败返回nullopt
std::optional<std::string> HttpGet(const std::string &url){
	URL_PARTS u=ParseUrl(url);
	std::string base=u.scheme+"://"+u.host+":"+std::to_string(u.port);
	httplib::Client cli(base);
	cli.set_follow_location(true);//跟随BMCLAPI的302
	cli.load_ca_cert_store(reinterpret_cast<const char*>(cacert_pem), cacert_pem_len);
	cli.set_connection_timeout(10,0);
	cli.set_read_timeout(30,0);
	auto res=cli.Get(u.path);
	if(!res||res->status!=200) return std::nullopt;
	return res->body;
}
//将UTF-8转为wchar_t
std::wstring Utf8ToWstring(const std::string &s){
	if(s.empty()) return L"";
	int len=MultiByteToWideChar(CP_UTF8,0,s.c_str(),(int)s.size(),nullptr,0);
	if(len<=0) return L"";
	std::wstring w(len,L'\0');
	MultiByteToWideChar(CP_UTF8,0,s.c_str(),(int)s.size(),&w[0],len);
	return w;
}
//wchar_t->UTF-8（Utf8ToWstring反向）
std::string WstringToUtf8(const std::wstring &w){
	if(w.empty()) return "";
	int len=WideCharToMultiByte(CP_UTF8,0,w.c_str(),(int)w.size(),nullptr,0,nullptr,nullptr);
	if(len<=0) return "";
	std::string s(len,'\0');
	WideCharToMultiByte(CP_UTF8,0,w.c_str(),(int)w.size(),&s[0],len,nullptr,nullptr);
	return s;
}
//文本输入，成功返回true
bool Ipt(std::string &sinput,const std::string &type){
	printf("%s>",type.c_str());
	fflush(stdout);
	if(!std::getline(std::cin,sinput)) return false;
	return true;
}
//文本输出
void Spr(const std::string &s){printf("%s\n",s.c_str());}
//按空格分割字符串成vector
std::vector<std::string> SplitBySpace(const std::string &s){
	std::vector<std::string> v;
	for(auto part:s|std::views::split(' ')){
		if(!std::ranges::empty(part)) v.emplace_back(part.begin(),part.end());
	}
	return v;
}
//通配*匹配任意字符序列,?匹配单字符
bool WildcardMatch(const std::string &pattern,const std::string &str){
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
std::vector<std::string> ExpandWildcardPath(const std::string &pattern){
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
			HANDLE h=FindFirstFileW(Utf8ToWstring(sub).c_str(),&fd);
			if(h==INVALID_HANDLE_VALUE) continue;
			do{
				if(wcscmp(fd.cFileName,L".")==0||wcscmp(fd.cFileName,L"..")==0) continue;
				//中间段必须是目录(后面还要拼\xxx)
				if(!is_last&&!(fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)) continue;
				next.push_back(base+"/"+WstringToUtf8(fd.cFileName));
			}while(FindNextFileW(h,&fd));
			FindClose(h);
		}
		paths.swap(next);
		if(paths.empty()) break;
	}
	return paths;
}
//5秒退出
void Exit0(){
	Spr(exit5);
	Sleep(5000);
	exit(0);
}
//检查版本存在
bool Remain(const std::string &ver){
	std::error_code ec;
	return !ver.empty()&&fs::is_directory(".minecraft/versions/"+ver,ec);
}
//解析非负整数索引,合法且<max返回true
bool ParseIndex(const std::string &s,int &idx,int max){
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
bool SaveJsonToFile(const std::string &path,const json &j){
	std::string tmp=path+".tmp";
	std::ofstream fout(tmp);
	if(!fout.is_open()) return false;
	fout<<j.dump(4);
	fout.flush();
	if(!fout.good()){fout.close();fs::remove(tmp);return false;}
	fout.close();
	if(!MoveFileExW(Utf8ToWstring(tmp).c_str(),Utf8ToWstring(path).c_str(),MOVEFILE_REPLACE_EXISTING)){
		fs::remove(tmp);
		return false;
	}
	return true;
}
//从json文件中读取配置
std::expected<json,std::string> LoadJsonFromFile(const std::string &path){
	std::ifstream fin(path);
	if(!fin.is_open()){return std::unexpected(file_fail+path);}
	json out;
	try{fin>>out;}catch(json::exception &e){return std::unexpected(std::string(json_fail)+e.what());}
	return out;
}
//打开网址
bool Web(const std::string &url){
	if(url.empty()) return false;
	if(!url.starts_with("http://")&&!url.starts_with("https://")) return false;
	HINSTANCE r=ShellExecuteW(nullptr,L"open",Utf8ToWstring(url).c_str(),nullptr,nullptr,SW_SHOWNORMAL);
	return (INT_PTR)r>32;
}
//打开文件夹,失败返回false
bool Dir(const std::string &folder){
	if(folder.empty()) return false;
	HINSTANCE r=ShellExecuteW(nullptr,L"open",Utf8ToWstring(folder).c_str(),nullptr,nullptr,SW_SHOWNORMAL);
	return (INT_PTR)r>32;//>32表示成功
}
//初始化
bool Init(){
	std::error_code ec;
	wchar_t buf[MAX_PATH];
	DWORD len=GetModuleFileNameW(nullptr,buf,MAX_PATH);
	if(len==0||len==MAX_PATH){
		Spr(init_fail+dir_fail);
		return false;
	}
	wchar_t *p=wcsrchr(buf,L'\\');
	if(!p){
		Spr(init_fail+dir_fail);
		return false;
	}
	*p=L'\0';//截掉文件名,保留目录
	DIR=WstringToUtf8(buf);
	//切换到程序所在目录,保证相对路径(.minecraft/.agcl)始终基于程序目录
	if(!SetCurrentDirectoryW(Utf8ToWstring(DIR).c_str())){
		Spr(init_fail+dir_fail);
		return false;
	}
	//数据目录
	fs::create_directory(CONF_DIR,ec);
	fs::create_directory(GAME_DIR,ec);
	//options.json
	if(!fs::is_regular_file(OPT_FILE,ec)){
		std::ofstream fout(OPT_FILE);
		if(fout.is_open()) fout<<DEFAULT_OPT.dump(4);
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
		Spr(init_fail+file_fail);
		return false;
	}
	//确认文件存在
	return true;
}
//扫描java
std::vector<std::string> ScanRegistryJava(){
	std::vector<std::string> result;
	//先查JAVA_HOME环境变量,现代JDK常不写注册表
	wchar_t jhome[MAX_PATH];
	DWORD jlen=GetEnvironmentVariableW(L"JAVA_HOME",jhome,MAX_PATH);
	if(jlen>0&&jlen<MAX_PATH){
		std::wstring exe=std::wstring(jhome)+L"\\bin\\java.exe";
		if(GetFileAttributesW(exe.c_str())!=INVALID_FILE_ATTRIBUTES) result.push_back(WstringToUtf8(exe));
	}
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
								result.push_back(WstringToUtf8(exe));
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
static bool ParseUint(const std::string &s,size_t &i,long long &out){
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
struct REL_VER{
	long long num[3]={0,0,0};//主.次.补丁
	int stage=0;//0=正式,1=rc,2=pre,越小越新
	long long stageNum=0;
	bool ok=false;
};
static REL_VER ParseRelease(const std::string &s){
	REL_VER r;
	size_t i=0;
	long long v;
	if(s.empty()||!std::isdigit(static_cast<unsigned char>(s[0]))) return r;
	if(!ParseUint(s,i,v)) return r;//第一段必须能解析
	r.num[0]=v;
	if(i<s.size()&&(s[i]=='w'||s[i]=='W')) return r;//快照格式
	if(i<s.size()&&s[i]=='.') i++;//一个点
	else{
		r.ok=true;
		return r;
	}//主版本无后缀
	if(ParseUint(s,i,v)){
		r.num[1]=v;
		if(i<s.size()&&s[i]=='.') i++;
	}
	if(ParseUint(s,i,v)) r.num[2]=v;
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
			if(ParseUint(t,j,n)) r.stageNum=n;
		}
	}
	r.ok=true;
	return r;
}
static int CmpRelease(const REL_VER &a, const REL_VER &b){
	for(int k=0;k<3;++k) if(a.num[k]!=b.num[k]) return a.num[k]<b.num[k]?-1:1;
	if(a.stage!=b.stage) return a.stage>b.stage?-1:1;//正式>rc>pre
	if(a.stageNum!=b.stageNum) return a.stageNum<b.stageNum?-1:1;
	return 0;
}
//快照24w14a形如<year>w<week><letter>
struct SNAP_VER{
	long long year=0,week=0;
	char letter=' ';
	bool ok=false;
};
static SNAP_VER ParseSnapshot(const std::string &s){
	SNAP_VER r;
	size_t i=0;
	long long y,w;
	if(!ParseUint(s,i,y)) return r;
	if(i>=s.size()||(s[i]!='w'&&s[i]!='W')) return r;
	i++;
	if(!ParseUint(s,i,w)) return r;
	if(i<s.size()) r.letter=static_cast<char>(std::tolower(static_cast<unsigned char>(s[i])));
	r.year=y;
	r.week=w;
	r.ok=true;
	return r;
}
bool VersionCompare(const std::string &a,const std::string &b){
	REL_VER ra=ParseRelease(a),rb=ParseRelease(b);
	if(ra.ok&&rb.ok){
		int c=CmpRelease(ra,rb);
		if(c!=0) return c<0;
		return a<b;//完全相等则不变
	}
	SNAP_VER sa=ParseSnapshot(a),sb=ParseSnapshot(b);
	if(sa.ok&&sb.ok){
		if(sa.year!=sb.year) return sa.year<sb.year;
		if(sa.week!=sb.week) return sa.week<sb.week;
		if(sa.letter!=sb.letter) return sa.letter<sb.letter;
		return a<b;
	}
	//混合类型(正式-快照或无法解析)
	return a<b;
}
//从manifest提取条目
std::vector<VERSION_ENTRY> ParseEntries(const json &manifest){
	std::vector<VERSION_ENTRY> v;
	if(!manifest.contains("versions")||!manifest["versions"].is_array()) return v;
	for(const auto &e:manifest["versions"]){
		VERSION_ENTRY ve;
		ve.id=e.value("id","");
		ve.release_time=e.value("releaseTime","");
		ve.type=e.value("type","");
		ve.url=e.value("url","");
		if(!ve.id.empty()) v.push_back(std::move(ve));
	}
	return v;
}
//获取版本清单并缓存
std::expected<std::reference_wrapper<const std::vector<VERSION_ENTRY>>,std::string> GetManifest(){
	if(manifest_loaded) return std::cref(manifest_entries);
	const std::vector<std::string> urls={"https://launchermeta.mojang.com/mc/game/version_manifest_v2.json","https://bmclapi2.bangbang93.com/mc/game/version_manifest_v2.json","https://launchermeta.mojang.com/mc/game/version_manifest.json","https://bmclapi2.bangbang93.com/mc/game/version_manifest.json"};
	std::string last_err=unknown_fail;
	for(const auto &url:urls){
		for(int attempt=1;attempt<=3;attempt++){
			auto body=HttpGet(url);
			if(!body||body->empty()){
				last_err=request_fail+url;
				if(attempt<3) Sleep(500);
				continue;
			}
			try{
				json j=json::parse(*body);
				auto entries=ParseEntries(j);
				if(entries.empty()){
					last_err=unknown_fail;
					break;
				}
				manifest_entries=std::move(entries);
				manifest_loaded=true;
				return std::cref(manifest_entries);
			}catch(json::exception &e){
				last_err=json_fail+url+" ("+e.what()+")";
				if(attempt<3) Sleep(500);
			}
		}
	}
	return std::unexpected(last_err);
}
//压缩整数列表,如[1,2,3,5,6,10]->"1~3,5~6,10"
std::string CompressNums(std::vector<int> nums){
	if(nums.empty()) return "";
	std::ranges::sort(nums);
	nums.erase(std::unique(nums.begin(),nums.end()),nums.end());
	std::string result;
	size_t i=0;
	while(i<nums.size()){
		size_t j=i;
		while(j+1<nums.size()&&nums[j+1]==nums[j]+1) j++;
		if(!result.empty()) result+=',';
		if(i==j) result+=std::to_string(nums[i]);
		else result+=std::to_string(nums[i])+"~"+std::to_string(nums[j]);
		i=j+1;
	}
	return result;
}
//压缩周数,保留两位,如[2..10]->"02~10"
std::string CompressWeeks(std::vector<int> weeks){
	if(weeks.empty()) return "";
	std::ranges::sort(weeks);
	weeks.erase(std::unique(weeks.begin(),weeks.end()),weeks.end());
	auto pad=[](int n){
		std::string s=std::to_string(n);
		return s.size()<2?("0"+s):s;
	};
	std::string result;
	size_t i=0;
	while(i<weeks.size()){
		size_t j=i;
		while(j+1<weeks.size()&&weeks[j+1]==weeks[j]+1) j++;
		if(!result.empty()) result+=',';
		if(i==j) result+=pad(weeks[i]);
		else result+=pad(weeks[i])+"~"+pad(weeks[j]);
		i=j+1;
	}
	return result;
}
//快照解析结果
struct SNAP_PARSED{
	int kind=0;//0=未知 1=rc 2=pre 3=new_snap 4=old_snap
	int num=0;
	int year=0,week=0;
	char letter=' ';
	std::string prefix;//rc/pre/new_snap的prefix,到数字前
};
//解析单个snapshot
SNAP_PARSED ParseSnap(const std::string &id){
	SNAP_PARSED r;
	//1.rc/pre/new_snap
	auto find_and_extract=[&](const std::string &key,int kind)->bool{
		size_t p=id.find(key);
		if(p==std::string::npos) return false;
		size_t np=p+key.size();
		while(np<id.size()&&id[np]=='-') np++;//兼容-rc1和-rc-1
		int num=0;
		size_t ns=np;
		while(np<id.size()&&std::isdigit(static_cast<unsigned char>(id[np]))) num=num*10+(id[np++]-'0');
		if(np==ns) return false;
		r.kind=kind;
		r.num=num;
		r.prefix=id.substr(0,ns);//到数字前
		return true;
	};
	if(find_and_extract("-rc",1)) return r;
	if(find_and_extract("-pre",2)) return r;
	if(find_and_extract("-snapshot-",3)) return r;
	//2.旧格式(year>w<week>[letter])
	{
		size_t i=0,ystart=i;
		while(i<id.size()&&std::isdigit(static_cast<unsigned char>(id[i]))) i++;
		if(i>ystart&&i<id.size()&&(id[i]=='w'||id[i]=='W')){
			size_t wstart=++i;
			while(i<id.size()&&std::isdigit(static_cast<unsigned char>(id[i]))) i++;
			if(i>wstart&&i<id.size()&&std::isalpha(static_cast<unsigned char>(id[i]))){
				SNAP_VER sv=ParseSnapshot(id);
				if(sv.ok){
					r.kind=4;
					r.year=(int)sv.year;
					r.week=(int)sv.week;
					r.letter=sv.letter;
					return r;
				}
			}
		}
	}
	return r;
}
//显示所有Release版本(按major.minor压缩patch)
void ShowReleases(const std::vector<VERSION_ENTRY> &all){
	std::map<std::pair<int,int>,std::pair<bool,std::vector<int>>> groups;
	for(const auto &e:all){
		if(e.type!="release") continue;
		REL_VER rv=ParseRelease(e.id);
		if(!rv.ok) continue;
		auto key=std::make_pair((int)rv.num[0],(int)rv.num[1]);
		auto &g=groups[key];
		ptrdiff_t dots=std::ranges::count(e.id,'.');
		if(dots==1) g.first=true;//有base,如1.21
		else g.second.push_back((int)rv.num[2]);//patch,如1.21.1
	}
	if(groups.empty()){Spr(rel_empty);return;}
	//按major.minor降序,26.4在最前,1.21在最后
	for(auto it=groups.rbegin();it!=groups.rend();++it){
		auto [major,minor]=it->first;
		auto &[has_base,patches]=it->second;
		std::string prefix=std::to_string(major)+"."+std::to_string(minor);
		std::string nums=CompressNums(std::move(patches));
		std::string line;
		if(has_base){
			//有base:1.21,1.21(.5),1.21(.1~2)
			line=prefix;
			if(!nums.empty()) line+="(."+nums+")";
		}
		else{
			//无base:1.19.1,1.19.1~3,1.19.1~2,5
			if(nums.empty()) continue;//理论上不会发生:无base必有patch
			line=prefix+"."+nums;
		}
		Spr(line);
	}
}
//显示愚人节版本
void ShowFools(){for(const auto &id:APRIL_FOOLS) Spr(id);}
//显示Ancient版本，若顺序不对则sort
void ShowAncients(const std::vector<VERSION_ENTRY> &all){
	std::vector<const VERSION_ENTRY*> list;
	for(const auto &e:all){
		if(e.type=="old_alpha"||e.type=="old_beta") list.push_back(&e);
	}
	if(list.empty()){Spr(rel_empty);return;}
	//官方manifest按releaseTime降序, 顺序不对则sort
	//官方manifest按releaseTime降序,sort兜底
	if(!std::ranges::is_sorted(list,std::greater{},[](const VERSION_ENTRY *p){return p->release_time;})) std::ranges::sort(list,std::greater{},[](const VERSION_ENTRY *p){return p->release_time;});
	for(const auto *p:list) Spr(p->id);
}
//显示指定版本的Snapshot(压缩REL_VER)，若顺序不对则sort
void ShowSnapshots(const std::string &target,const std::vector<VERSION_ENTRY> &all){
	//1.收集release
	std::vector<std::pair<std::string,std::string>> releases;
	for(const auto &e:all) if(e.type=="release") releases.emplace_back(e.id,e.release_time);
	if(releases.empty()){Spr(rel_empty);return;}
	//检查是否有序，否则sort
	if(!std::ranges::is_sorted(releases,std::greater{},[](const auto &p){return p.second;})) std::ranges::sort(releases,std::greater{},[](const auto &p){return p.second;});
	//2.定位时间窗口(upper包含,lower不包含)
	std::string upper_time,lower_time;
	auto it=std::ranges::find_if(releases,[&](const auto &p){return p.first==target;});
	if(it!=releases.end()){
		//①存在:本release~前一个release(降序下更早的在it+1)
		upper_time=it->second;
		if(std::next(it)!=releases.end()) lower_time=std::next(it)->second;
	}
	else{
		//②或③:不存在,比较是否高于最新(front)
		REL_VER tv=ParseRelease(target);
		if(!tv.ok){Spr(error_par);return;}
		REL_VER latest=ParseRelease(releases.front().first);
		if(CmpRelease(tv,latest)<=0){Spr(ver_fail+target);return;}
		//高于最新:最新release之后的全部snapshot
		lower_time=releases.front().second;
	}
	//3.收集并分类
	std::map<std::string,std::vector<int>> rc,pre,new_snap;
	std::map<std::pair<int,char>,std::vector<int>> old_snap;
	for(const auto &e:all){
		if(e.type!="snapshot") continue;
		if(std::ranges::contains(APRIL_FOOLS,e.id)) continue;
		if(!upper_time.empty()&&e.release_time>upper_time) continue;
		if(!lower_time.empty()&&e.release_time<lower_time) continue;
		SNAP_PARSED sp=ParseSnap(e.id);
		if(sp.kind==1) rc[sp.prefix].push_back(sp.num);
		else if(sp.kind==2) pre[sp.prefix].push_back(sp.num);
		else if(sp.kind==3) new_snap[sp.prefix].push_back(sp.num);
		else if(sp.kind==4) old_snap[{sp.year,sp.letter}].push_back(sp.week);
	}
	//4.输出:rc->pre->new_snap->old_snap
	bool any=false;
	auto out_group=[&](const std::map<std::string,std::vector<int>> &g){
		for(auto &[prefix,nums]:g){
			if(nums.empty()) continue;
			any=true;
			std::vector<int> copy=nums;
			Spr(prefix+CompressNums(std::move(copy)));
		}
	};
	out_group(rc);
	out_group(pre);
	out_group(new_snap);
	for(auto &[yl,weeks]:old_snap){
		any=true;
		Spr(std::to_string(yl.first)+"w"+CompressWeeks(std::move(weeks))+yl.second);
	}
	if(!any) Spr(gets_no_snap);
}
//扫描minecraft游戏版本
std::vector<GAME> ScanGames(){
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
	std::ranges::sort(result,[](const GAME &a,const GAME &b){return VersionCompare(a.ver,b.ver);});
	return result;
}
//解析"java version\"1.8.0_381\""或"openjdk version\"17.0.8\"",返回主版本号(8/11/17/21),失败返回0
int ParseJavaVersionOutput(const std::string &out){
	size_t p=out.find("version \"");
	if(p==std::string::npos) return -1;
	p+=9;//跳过"version\""
	std::string v;
	while(p<out.size()&&out[p]!='"'&&out[p]!='.') v+=out[p++];
	if(v.empty()) return -1;
	if(v=="1"){
		//"1.8.0"格式,主版本是8
		if(p<out.size()&&out[p]=='.'){
			p++;
			int major=0;
			while(p<out.size()&&std::isdigit(static_cast<unsigned char>(out[p]))) major=major*10+(out[p++]-'0');
			return major;
		}
		return -1;
	}
	int major=0;
	for(char c:v) major=major*10+(c-'0');
	return major;
}
//检测java程序可用性,可用时通过version返回主版本号(如"8"/"17"/"21")
bool CheckJavaRuns(const std::string &exe_path,std::string &version){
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
	SetHandleInformation(hRead,HANDLE_FLAG_INHERIT,0);
	
	//NUL设备作为stdin,必须可继承,且在CreateProcess之后才能关
	HANDLE hNul=CreateFileW(L"NUL",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,OPEN_EXISTING,0,nullptr);

	si.dwFlags=STARTF_USESTDHANDLES|STARTF_USESHOWWINDOW;
	si.wShowWindow=SW_HIDE;
	si.hStdOutput=hWrite;
	si.hStdError=hWrite;
	si.hStdInput=(hNul!=INVALID_HANDLE_VALUE)?hNul:GetStdHandle(STD_INPUT_HANDLE);
	
	DWORD flags=CREATE_NO_WINDOW;
	std::wstring wpath=Utf8ToWstring(exe_path);
	std::wstring cmd=L"\""+wpath+L"\" -version";
	std::vector<wchar_t> buf(cmd.begin(),cmd.end());
	buf.push_back(L'\0');
	
	CloseHandle(hWrite);//父进程关写端,否则ReadFile读不到EOF
	
	BOOL created=CreateProcessW(nullptr,buf.data(),nullptr,nullptr,TRUE,flags,nullptr,nullptr,&si,&pi);
	if(hNul!=INVALID_HANDLE_VALUE) CloseHandle(hNul);//CreateProcess之后关
	if(!created){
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
		int major=ParseJavaVersionOutput(out);
		if(major>0) version=std::to_string(major);
	}
	return usable;
}
//加载java列表
bool LoadJava(){
	java_loaded=true;
	auto r=LoadJsonFromFile(JAVA_FILE);
	if(!r){
		//读不了(不存在或损坏)就重建,下次SaveJava会尝试写盘
		java_data=json::object({{"list",json::array()},{"use","auto"}});
		java_writable=true;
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
bool SaveJava(){
	if(!java_loaded) LoadJava();
	if(!java_writable) return false;
	return SaveJsonToFile(JAVA_FILE,java_data);
}
//同步结果
struct SYNC_RESULT{unsigned short added=0,removed=0;};
//启动时同步Java列表:注册表新增的加入,现有条目验证失败则移除
bool SyncJava(SYNC_RESULT &res,bool quick=false){
	res.added=0;
	res.removed=0;
	if(!java_loaded) LoadJava();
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
			else ok=CheckJavaRuns(path,ver);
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
	std::vector<std::string> candidates=ScanRegistryJava();
	for(const auto &exe:candidates){
		//SyncJava 里
		std::string ver;
		if(std::ranges::contains(list,exe,[](const json &item){return item.value("path","");})) continue;
		if(CheckJavaRuns(exe,ver)){//新条目必须完整检测一次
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
//递归加载版本json
std::optional<json> LoadVersionJson(const std::string &ver,int depth=0){
	if(depth>8) return std::nullopt;//防止循环inheritsFrom导致无限递归
	std::string path=".minecraft/versions/"+ver+"/"+ver+".json";
	std::ifstream fin(path);
	if(!fin.is_open()) return std::nullopt;
	json mcv;
	try{fin>>mcv;}catch(json::exception&){return std::nullopt;}
	if(!mcv.contains("inheritsFrom")||!mcv["inheritsFrom"].is_string()){
		//最底层(原版):没有jar字段时用自身版本名
		if(!mcv.contains("jar")||!mcv["jar"].is_string()||mcv["jar"].get<std::string>().empty()) mcv["jar"]=ver;
		return mcv;
	}
	std::string parent=mcv["inheritsFrom"].get<std::string>();
	auto p=LoadVersionJson(parent,depth+1);
	if(!p) return std::nullopt;
	json merged=std::move(*p);
	//libraries:按group:artifact去重,子覆盖父
	if(mcv.contains("libraries")&&mcv["libraries"].is_array()){
		if(!merged.contains("libraries")||!merged["libraries"].is_array()) merged["libraries"]=json::array();
		auto &arr=merged["libraries"];
		for(auto &lib:mcv["libraries"]){
			std::string name=lib.value("name","");
			//取group:artifact作为键;native条目要带上classifier,避免和主jar误合并
			std::string key=name;
			size_t p1=name.find(':');
			size_t p2=(p1!=std::string::npos)?name.find(':',p1+1):std::string::npos;
			if(p2!=std::string::npos) key=name.substr(0,p2);
			if(lib.contains("natives")&&lib["natives"].is_object()){
				std::string cls=lib["natives"].value("windows","");
				if(!cls.empty()) key+="|"+cls;
			}
			auto it=std::ranges::find_if(arr,[&](const json &x){
				std::string xn=x.value("name","");
				size_t x1=xn.find(':');
				size_t x2=(x1!=std::string::npos)?xn.find(':',x1+1):std::string::npos;
				std::string xk=(x2!=std::string::npos)?xn.substr(0,x2):xn;
				if(x.contains("natives")&&x["natives"].is_object()){
					std::string cls=x["natives"].value("windows","");
					if(!cls.empty()) xk+="|"+cls;
				}
				return xk==key;
			});
			if(!key.empty()&&it!=arr.end()) *it=lib;
			else arr.push_back(lib);
		}
	}
	//arguments:父在前子在后拼接,jvm和game分别处理
	if(mcv.contains("arguments")&&mcv["arguments"].is_object()){
		auto &a=mcv["arguments"];
		if(!merged.contains("arguments")||!merged["arguments"].is_object()) merged["arguments"]=json::object();
		auto &marg=merged["arguments"];
		for(const auto &key:{"jvm","game"}){
			if(a.contains(key)&&a[key].is_array()){
				auto &dst=marg[key];
				if(!dst.is_array()) dst=json::array();
				for(auto &x:a[key]) dst.push_back(x);
			}
		}
	}
	//其余字段:子覆盖父(mainClass/id/assetIndex/jar等)
	for(auto &[k,v]:mcv.items()){
		if(k=="libraries"||k=="arguments"||k=="inheritsFrom") continue;
		merged[k]=v;
	}
	return merged;
}
int GetRequiredJava(const std::string &ver){
	auto opt=LoadVersionJson(ver);
	if(opt&&opt->contains("javaVersion")&&(*opt)["javaVersion"].is_object()){
		auto &jv=(*opt)["javaVersion"];
		if(jv.contains("majorVersion")&&jv["majorVersion"].is_number()) return jv["majorVersion"].get<int>();
	}
	REL_VER r=ParseRelease(ver);
	if(!r.ok) return 8;
	if(r.num[0]==1){
		if(r.num[1]>20) return 21;
		if(r.num[1]==20&&r.num[2]>=5) return 21;
		if(r.num[1]>=18) return 17;
		if(r.num[1]>=17) return 16;
	}
	return 8;
}
std::string SelectJava(const std::string &ver){
	std::string use=java_data.value("use","auto");
	if(use!="auto"&&fs::is_regular_file(use)) return use;//用户指定
	//auto:选满足要求的最小主版本
	int require=GetRequiredJava(ver);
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
bool LoadOptions(){
	opt_loaded=true;
	auto r=LoadJsonFromFile(OPT_FILE);
	if(!r){
		config=DEFAULT_OPT;
		opt_writable=true;
		return false;
	}
	config=*r;
	if(!config.is_object()){
		config=DEFAULT_OPT;
		opt_writable=true;
		return false;
	}
	opt_writable=true;
	return true;
}
//保存配置
bool SaveOptions(){
	if(!opt_writable) return false;
	return SaveJsonToFile(OPT_FILE,config);
}
//获取配置(存在->True,将key的value赋值到out_val)
std::optional<std::string> GetOpt(const std::string &key){
	if(!opt_loaded) LoadOptions();
	auto it=config.find(key);
	if(it==config.end()||!it->is_string()) return std::nullopt;
	return it->get<std::string>();
}
//设置配置options.json
std::expected<void,std::string> SetOpt(const std::string &key,const std::string &val){
	if(!opt_loaded) LoadOptions();
	if(!opt_writable) return std::unexpected(write_fail+permission_fail);
	json next=config;
	next[key]=val;
	if(!SaveJsonToFile(OPT_FILE,next)) return std::unexpected(options_fail+permission_fail);
	config=std::move(next);
	return {};
}
//版本配置路径
std::string VerFilePath(const std::string &ver){
	if(!Remain(ver)) return "";
	else return GAME_DIR+"/"+ver+".json";
}
//加载版本配置
bool LoadVer(const std::string &ver){
	if(!Remain(ver)) return false;
	auto r=LoadJsonFromFile(VerFilePath(ver));
	if(!r||!r->is_object()){ver_config=json::object();return false;}
	ver_config=std::move(*r);
	return true;
}
//写入版本配置
std::expected<void,std::string> SetVerOpt(const std::string &key,const std::string &val,const std::string &ver){
	if(!Remain(ver)) return std::unexpected(ver_fail+ver);
	json next=ver_config;
	next[key]=val;
	if(!SaveJsonToFile(VerFilePath(ver),next)) return std::unexpected(write_fail+VerFilePath(ver));
	ver_config=std::move(next);
	return {};
}
//删除版本独立配置项
std::expected<void,std::string> EraseVerOpt(const std::string &key,const std::string &ver){
	if(!Remain(ver)) return std::unexpected(ver_fail+ver);
	json next=ver_config;
	next.erase(key);
	if(!SaveJsonToFile(VerFilePath(ver),next)) return std::unexpected(write_fail+VerFilePath(ver));
	ver_config=std::move(next);
	return {};
}
//输出设置项
std::optional<std::string> GetEffOpt(const std::string &key,const std::string &ver){
	if(Remain(ver)){
		//Launch/DoSet等进入版本子模式时已LoadVer(ver),直接查缓存,避免每次读盘
		auto it=ver_config.find(key);
		if(it!=ver_config.end()&&it->is_string()){
			std::string s=it->get<std::string>();
			if(!s.empty()) return s;
		}
	}
	return GetOpt(key);
}
//命令解析
bool ParseLine(const std::string &line,std::vector<std::string> &args){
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
static Fn FarprocCast(FARPROC fp){
	union {FARPROC src;Fn dst;} u{fp};
	return u.dst;
}
void MemOptimize(){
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
			auto pSetCache=FarprocCast<PFN_SetSystemFileCacheSize>(raw);
			if(pSetCache(0,0,0)) didSetCache=TRUE;
		}
	}
	if(!didSetCache){
		HMODULE hPsapi=LoadLibraryA("psapi.dll");
		if(hPsapi){
			FARPROC raw=GetProcAddress(hPsapi,"EmptyWorkingSet");
			if(raw){
				auto pEmptyWS=FarprocCast<PFN_EmptyWorkingSet>(raw);
				pEmptyWS(GetCurrentProcess());
			}
			FreeLibrary(hPsapi);
		}
	}
}
//memuse为auto时可用物理内存80%
std::string ResolveMemuseAuto(){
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
std::string ResolveMemmgrAuto(const std::string &memuse,const std::string &java_ver){
	//解析memuse到MB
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
	if(jv>=23) return "gz";//JDK 23+: 分代默认,只要UseZGC
	if(jv>=21) return "gz_EXP";//JDK 21/22: 需要解锁+ZGenerational
	if(jv>=15) return "oz";
	return "g1";
}
//根据当前配置生成默认JVM参数
std::vector<std::string> DefaultJvmArgs(const std::string &memuse,const std::string &memmgr){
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
	else if(memmgr.starts_with("gz")){
		v.push_back("-XX:+UseZGC");
		if(memmgr=="gz_EXP"){//实验性
			v.push_back("-XX:+UnlockExperimentalVMOptions");
			v.push_back("-XX:+ZGenerational");
		}
	}
	return v;
}
//把用户自定义参数和缺失的默认项合并
std::vector<std::string> MergeJvmArgs(const std::string &custom,const std::string &memuse,const std::string &memmgr){
	std::vector<std::string> v=SplitBySpace(custom);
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
		for(const auto &d:DefaultJvmArgs(memuse,memmgr)){
			if(d.starts_with("-Xms")||d.starts_with("-Xmx")||d.starts_with("-Dfile.encoding")) continue;
			v.push_back(d);
		}
	}
	return v;
}
//group:artifact:version[:classifier]->libraries相对路径
std::string LibPath(const std::string &name){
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
bool RuleAllowed(const json &rules){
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
// 占位符替换, assets_root恒为全局, .minecraft/assets,不随版本隔离
std::string ReplaceVars(const std::string &s,const std::string &ver,const std::string &game_dir,const std::string &assets_root,const std::string &natives,const std::string &cp,const std::string &asset_index){
	std::string r=s;
	auto rep=[&](const std::string &k,const std::string &v){
		size_t p=0;
		while((p=r.find(k,p))!=std::string::npos){
			r.replace(p,k.size(),v);
			p+=v.size();
		}
	};
	rep("${version_name}",ver);
	rep("${game_directory}",game_dir);
	rep("${assets_root}",assets_root);
	rep("${assets_index_name}",asset_index);
	rep("${natives_directory}",natives);
	rep("${classpath}",cp);
	rep("${launcher_name}","AgCl");
	rep("${launcher_version}","1.0");
	rep("${auth_player_name}","AgClPlayer");
	rep("${auth_uuid}","00000000000000000000000000000000");
	rep("${auth_access_token}","0");
	rep("${user_type}","legacy");
	rep("${version_type}","release");
	//Forge 1.13+的jvm参数里会用这三个占位符,不替换会在参数解析阶段崩
	rep("${library_directory}",".minecraft/libraries");
	rep("${classpath_separator}",";");
	rep("${game_assets}",assets_root);
	return r;
}
//解压zip到目录(仅dll,用于natives)
std::string PsQuote(const std::string &s){
	std::string r="'";
	for(char c:s){if(c=='\'') r+="''"; else r+=c;}
	return r+"'";
}
void ExtractNatives(const std::string &zip_path,const std::string &dest){
	std::wstring cmd=L"powershell -NoProfile -Command \"Expand-Archive -LiteralPath "+Utf8ToWstring(PsQuote(zip_path))+L" -DestinationPath "+Utf8ToWstring(PsQuote(dest))+L" -Force\"";
	STARTUPINFOW si{sizeof(si)};
	si.dwFlags=STARTF_USESHOWWINDOW;
	si.wShowWindow=SW_HIDE;
	PROCESS_INFORMATION pi{};
	std::vector<wchar_t> buf(cmd.begin(),cmd.end()); buf.push_back(0);
	if(!CreateProcessW(nullptr,buf.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi)){
		Spr(native_unzip_fail+zip_path);
		return;
	}
	WaitForSingleObject(pi.hProcess,30000);
	DWORD code=1;
	GetExitCodeProcess(pi.hProcess,&code);
	CloseHandle(pi.hProcess);
	CloseHandle(pi.hThread);
	if(code!=0) Spr(native_unzip_fail+zip_path);
}
//把version json的arguments.jvm/game数组展开到out
void CollectArgs(const json &arr,std::vector<std::string> &out,const std::string &ver,const std::string &game_dir,const std::string &assets_root,const std::string &natives,const std::string &cp,const std::string &asset_index){
	for(auto &x:arr){
		if(x.is_string()) out.push_back(ReplaceVars(x.get<std::string>(),ver,game_dir,assets_root,natives,cp,asset_index));
		else if(x.is_object()&&x.contains("value")){
			//有rules时按rules过滤(macOS专用参数如-XstartOnFirstThread在Windows上加了会报错)
			if(x.contains("rules")&&!RuleAllowed(x["rules"])) continue;
			auto &v=x["value"];
			if(v.is_string()) out.push_back(ReplaceVars(v.get<std::string>(),ver,game_dir,assets_root,natives,cp,asset_index));
			else if(v.is_array()) for(auto &y:v) if(y.is_string()) out.push_back(ReplaceVars(y.get<std::string>(),ver,game_dir,assets_root,natives,cp,asset_index));
		}
	}
}
//启动后最大化/最小化窗口
struct WIN_FIND_CTX{
	std::wstring title_part;
	std::wstring cls_part;
	HWND found=nullptr;
};
BOOL CALLBACK FindGameWindowProc(HWND hwnd,LPARAM lp){
	auto *ctx=reinterpret_cast<WIN_FIND_CTX*>(lp);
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
DWORD WINAPI WindowCtlThread(LPVOID lp){
	int flag=reinterpret_cast<std::intptr_t>(lp);
	for(int i=0;i<60;i++){
		WIN_FIND_CTX ctx;
		ctx.title_part=L"Minecraft";
		ctx.cls_part=L"GLFW30";
		EnumWindows(FindGameWindowProc,reinterpret_cast<LPARAM>(&ctx));
		if(!ctx.found){
			ctx.cls_part=L"LWJGL";
			EnumWindows(FindGameWindowProc,reinterpret_cast<LPARAM>(&ctx));
		}
		if(ctx.found){
			ShowWindow(ctx.found,flag);
			break;
		}
		Sleep(500);
	}
	return 0;
}
//将Mojang官方下载域名替换为BMCLAPI镜像
std::string RepUrl(std::string u){
	static const std::pair<std::string,std::string> MAP[]={
		{"https://launchermeta.mojang.com/","https://bmclapi2.bangbang93.com/"},
		{"https://launcher.mojang.com/","https://bmclapi2.bangbang93.com/"},
		{"https://piston-data.mojang.com/","https://bmclapi2.bangbang93.com/"},
		{"https://libraries.minecraft.net/","https://bmclapi2.bangbang93.com/maven/"},
		{"https://resources.download.minecraft.net/","https://bmclapi2.bangbang93.com/assets/"},
		{"https://piston-meta.mojang.com/","https://bmclapi2.bangbang93.com/"}
	};
	for(const auto &[from,to]:MAP){
		if(u.starts_with(from)) return to+u.substr(from.size());
	}
	return u;
}
//下载文件到dest,成功返回true,先下到.tmp再rename,避免中断留下半截文件
bool DownloadFile(const std::string &url,const std::string &dest){
	std::error_code ec;
	auto parent=fs::path(dest).parent_path();
	if(!parent.empty()) fs::create_directories(parent,ec);
	std::string tmp=dest+".tmp";
	URL_PARTS u=ParseUrl(url);
	std::string base=u.scheme+"://"+u.host+":"+std::to_string(u.port);
	httplib::Client cli(base);
	cli.set_follow_location(true);
	cli.load_ca_cert_store(reinterpret_cast<const char*>(cacert_pem), cacert_pem_len);
	cli.set_connection_timeout(10,0);
	cli.set_read_timeout(60,0);//下载大文件时放宽
	auto res=cli.Get(u.path);
	if(!res||res->status!=200) return false;
	std::ofstream fout(tmp,std::ios::binary);
	if(!fout.is_open()) return false;
	fout.write(res->body.data(),res->body.size());
	fout.close();
	if(!fout.good()){fs::remove(tmp,ec);return false;}
	if(!MoveFileExW(Utf8ToWstring(tmp).c_str(),Utf8ToWstring(dest).c_str(),MOVEFILE_REPLACE_EXISTING)){
		fs::remove(tmp,ec);
		return false;
	}
	return true;
}
//下载原版游戏(版本json+客户端jar+libraries, 无assets)
bool DownloadVersion(const std::string &target){
	//1.从manifest找目标版本
	auto r=GetManifest();
	if(!r){Spr(version_manifest_fail+r.error());return false;}
	const auto &entries=r->get();
	auto it=std::ranges::find_if(entries,[&](const VERSION_ENTRY &e){return e.id==target;});
	if(it==entries.end()){Spr(ver_fail+target);return false;}
	if(it->url.empty()){Spr(download_url_miss+target);return false;}
	Spr(download_start+target);
	//2.下载版本json
	std::string ver_dir=".minecraft/versions/"+target;
	std::string ver_json=ver_dir+"/"+target+".json";
	std::error_code ec;
	fs::create_directories(ver_dir,ec);
	if(!DownloadFile(RepUrl(it->url),ver_json)){Spr(download_json_fail);return false;}
	//3.解析版本json
	json mcv;
	try{
		std::ifstream fin(ver_json);
		if(!fin.is_open()){Spr(launch_json_miss+ver_json);return false;}
		fin>>mcv;
	}catch(json::exception&){Spr(launch_json_fail);return false;}
	//4.收集并下载(客户端jar、assets索引、libraries)
	int done=0,total=0;
	std::vector<std::string> failed;
	auto try_down=[&](const std::string &url,const std::string &dest,const std::string &label){
		total++;
		if(DownloadFile(url,dest)) done++;
		else failed.push_back(label);
	};
	//4.1 客户端jar
	if(mcv.contains("downloads")&&mcv["downloads"].is_object()&&mcv["downloads"].contains("client")){
		auto &c=mcv["downloads"]["client"];
		std::string url=c.value("url","");
		if(!url.empty()) try_down(RepUrl(url),ver_dir+"/"+target+".jar",target+".jar");
	}
	//4.2 assets索引
	if(mcv.contains("assetIndex")&&mcv["assetIndex"].is_object()){
		auto &ai=mcv["assetIndex"];
		std::string id=ai.value("id","");
		std::string url=ai.value("url","");
		if(!id.empty()&&!url.empty()) try_down(RepUrl(url),".minecraft/assets/indexes/"+id+".json","assets/indexes/"+id+".json");
	}
	//4.3 libraries(含natives,启动时ExtractNatives要用)
	if(mcv.contains("libraries")&&mcv["libraries"].is_array()){
		for(auto &lib:mcv["libraries"]){
			if(!lib.is_object()) continue;
			if(lib.contains("rules")&&!RuleAllowed(lib["rules"])) continue;
			std::string name=lib.value("name","");
			if(name.empty()) continue;
			//native条目:优先用downloads.classifiers,老版本回退到LibPath拼classifier
			if(lib.contains("natives")&&lib["natives"].is_object()){
				std::string classifier=lib["natives"].value("windows","");
				if(classifier.empty()) continue;
				size_t pa=classifier.find("${arch}");
				if(pa!=std::string::npos) classifier.replace(pa,7,"64");
				std::string path,url;
				if(lib.contains("downloads")&&lib["downloads"].is_object()&&lib["downloads"].contains("classifiers")){
					auto &cls=lib["downloads"]["classifiers"];
					if(cls.contains(classifier)&&cls[classifier].is_object()){
						path=cls[classifier].value("path","");
						url=cls[classifier].value("url","");
					}
				}
				if(path.empty()) path=LibPath(name+":"+classifier);
				if(path.empty()) continue;
				if(url.empty()) url="https://bmclapi2.bangbang93.com/maven/"+path;
				else url=RepUrl(url);
				try_down(url,".minecraft/libraries/"+path,path);
				continue;
			}
			//非native条目:下载artifact
			std::string path,url;
			if(lib.contains("downloads")&&lib["downloads"].is_object()&&lib["downloads"].contains("artifact")){
				auto &art=lib["downloads"]["artifact"];
				path=art.value("path","");
				url=art.value("url","");
			}
			if(path.empty()) path=LibPath(name);
			if(path.empty()) continue;
			if(url.empty()) url="https://bmclapi2.bangbang93.com/maven/"+path;
			else url=RepUrl(url);
			try_down(url,".minecraft/libraries/"+path,path);
		}
	}
	//5.输出结果
	Spr(download_ok+std::to_string(done)+"/"+std::to_string(total));
	if(!failed.empty()){
		Spr(download_partial);
		for(size_t i=0;i<failed.size()&&i<10;i++) Spr("  "+failed[i]);
		if(failed.size()>10) Spr("  ...");
		return false;
	}
	//6.刷新版本列表,下载完成后 game show 立即能看到
	games=ScanGames();
	return true;
}
//启动脚本
void Launch(const std::string &ver){
	//1.路径
	std::string mc_dir=".minecraft";
	std::string ver_dir=mc_dir+"/versions/"+ver;
	//递归合并inheritsFrom父版本,Forge/OptiFine/整合包必须走这条路径
	auto opt=LoadVersionJson(ver);
	if(!opt){
		Spr(launch_json_miss+ver_dir+"/"+ver+".json");
		return;
	}
	json mcv=std::move(*opt);
	//将版本配置写入缓存
	LoadVer(ver);
	//2.是否隔离
	std::string game_dir=(GetEffOpt("verdiv",ver).value_or("")=="1")?ver_dir:mc_dir;
	//assets和libraries是全局共享的,不随版本隔离
	std::string assets_root=mc_dir+"/assets";
	//3.选java
	std::string java_exe=SelectJava(ver);
	if(java_exe.empty()){
		Spr(launch_java_pre+ver+launch_java_mid+std::to_string(GetRequiredJava(ver))+launch_java_suf);
		return;
	}
	//4.natives目录
	std::string natives_dir=ver_dir+"/natives";
	std::error_code ec;
	fs::create_directories(natives_dir,ec);
	if(ec){
		Spr(native_create_fail+natives_dir);
		return;
	}
	//5.拼classpath+解压natives
	std::string cp;
	std::string asset_index;
	if(mcv.contains("assetIndex")&&mcv["assetIndex"].is_object()) asset_index=mcv["assetIndex"].value("id","");
	if(asset_index.empty()) asset_index=mcv.value("assets","");
	if(!mcv.contains("libraries")||!mcv["libraries"].is_array()){
		Spr(launch_no_libs);
		return;
	}
	bool do_fileck=(GetEffOpt("fileck",ver).value_or("1")=="1");
	std::vector<std::string> missing_libs;
	for(auto &lib:mcv["libraries"]){
		if(!lib.is_object()) continue;
		if(lib.contains("rules")&&!RuleAllowed(lib["rules"])) continue;
		std::string name=lib.value("name","");
		if(name.empty()) continue;
		//判断native条目
		//老式(1.18及以前):有natives字段,classifier里可能含${arch}
		//新式(1.19+):无natives字段,name形如group:artifact:version:natives-windows
		bool is_native=false;
		bool old_style=false;
		std::string native_classifier;
		if(lib.contains("natives")&&lib["natives"].is_object()){
			is_native=true;
			old_style=true;
			native_classifier=lib["natives"].value("windows","");
			size_t pa=native_classifier.find("${arch}");
			if(pa!=std::string::npos) native_classifier.replace(pa,7,"64");
		}
		else{
			size_t p1=name.find(':');
			size_t p2=(p1!=std::string::npos)?name.find(':',p1+1):std::string::npos;
			size_t p3=(p2!=std::string::npos)?name.find(':',p2+1):std::string::npos;
			if(p3!=std::string::npos){
				std::string cls=name.substr(p3+1);
				if(cls.starts_with("natives-")){
					is_native=true;
					native_classifier=cls;
				}
			}
		}
		if(is_native){
			if(native_classifier.empty()) continue;
			//老式:name里没有classifier,需要拼;新式:name已带classifier
			std::string full_name=old_style?(name+":"+native_classifier):name;
			std::string np=LibPath(full_name);
			if(np.empty()) continue;
			ExtractNatives(mc_dir+"/libraries/"+np,natives_dir);
		}
		else{
			std::string path=LibPath(name);
			if(path.empty()) continue;
			std::string abs=mc_dir+"/libraries/"+path;
			if(do_fileck&&!fs::is_regular_file(abs,ec)){
				missing_libs.push_back(path);
				continue;
			}
			cp+=(cp.empty()?"":";")+abs;
		}
	}
	if(!missing_libs.empty()){
		Spr(launch_miss_libs_pre+std::to_string(missing_libs.size())+launch_miss_libs_suf);
		for(size_t i=0;i<missing_libs.size()&&i<5;i++) Spr("  "+missing_libs[i]);
		if(missing_libs.size()>5) Spr("...");
	}
	//加游戏jar
	std::string jar=mcv.value("jar","");
	if(jar.empty()) jar=ver;
	//jar可能指向其他版本(如Forge继承原版),统一按jar名定位到对应版本目录
	cp+=";"+mc_dir+"/versions/"+jar+"/"+jar+".jar";
	
	//6.JVM参数游戏参数
	std::vector<std::string> jvm;
	std::vector<std::string> game;
	//从配置读memuse/memmgr/args
	std::string memuse=GetEffOpt("memuse",ver).value_or("");
	std::string memmgr=GetEffOpt("memmgr",ver).value_or("");
	std::string args_raw=GetEffOpt("args",ver).value_or("");
	if(memuse=="auto"||memuse.empty()) memuse=ResolveMemuseAuto();
	if(memmgr=="auto"||memmgr.empty()){
		std::string jver;
		auto it=std::ranges::find_if(java_data["list"],[&](const json &item){return item.value("path","")==java_exe;});
		if(it!=java_data["list"].end()) jver=it->value("version","");
		memmgr=ResolveMemmgrAuto(memuse,jver);
	}
	if(args_raw.empty()) args_raw="d";
	//先从版本json取jvm参数,再追加默认/用户参数,使用户设置的-Xmx/GC能覆盖版本json里的
	if(mcv.contains("arguments")&&mcv["arguments"].is_object()){
		auto &a=mcv["arguments"];
		if(a.contains("jvm")&&a["jvm"].is_array()) CollectArgs(a["jvm"],jvm,ver,game_dir,assets_root,natives_dir,cp,asset_index);
	}
	if(args_raw=="d"){
		auto defs=DefaultJvmArgs(memuse,memmgr);
		jvm.insert(jvm.end(),defs.begin(),defs.end());
	}
	else{
		auto mer=MergeJvmArgs(args_raw,memuse,memmgr);
		jvm.insert(jvm.end(),mer.begin(),mer.end());
	}
	//旧版本json没有arguments.jvm,需手动补java.library.path
	//1.13+的json已经在CollectArgs里带了,natives的库在这里不会重复加
	bool has_lib_path=false;
	for(const auto &s:jvm) if(s.starts_with("-Djava.library.path")){has_lib_path=true;break;}
	if(!has_lib_path) jvm.push_back("-Djava.library.path="+natives_dir);
	//game参数
	if(mcv.contains("arguments")&&mcv["arguments"].is_object()){
		auto &a=mcv["arguments"];
		if(a.contains("game")&&a["game"].is_array()) CollectArgs(a["game"],game,ver,game_dir,assets_root,natives_dir,cp,asset_index);
	}
	else if(mcv.contains("minecraftArguments")){
		std::string ma=mcv["minecraftArguments"].get<std::string>();
		std::vector<std::string> toks=SplitBySpace(ma);
		for(auto &t:toks) game.push_back(ReplaceVars(t,ver,game_dir,assets_root,natives_dir,cp,asset_index));
	}
	//7.窗口尺寸
	std::string winsz=GetEffOpt("winsz",ver).value_or("");
	if(winsz=="f"||winsz=="F") game.push_back("--fullscreen");
	else if(winsz=="M"||winsz=="m"){
		int flag=(winsz=="M")?SW_MAXIMIZE:SW_MINIMIZE;
		HANDLE h=CreateThread(nullptr,0,WindowCtlThread,reinterpret_cast<LPVOID>(static_cast<std::intptr_t>(flag)),0,nullptr);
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
	std::string memopt=GetEffOpt("memopt",ver).value_or("");
	if(memopt=="1") MemOptimize();
	//9.拼完整命令行
	std::vector<std::string> cmd;
	cmd.push_back(java_exe);
	for(auto &s:jvm) if(!s.empty()) cmd.push_back(s);
	cmd.push_back("-cp");
	cmd.push_back(cp);
	std::string main_class=mcv.value("mainClass","");
	if(main_class.empty()){
		Spr(launch_no_main);
		return;
	}
	cmd.push_back(main_class);
	for(auto &s:game) if(!s.empty()) cmd.push_back(s);
	//10.CreateProcessW
	// Launch 里拼 cmd 之后
	std::wstring wcmd;
	for(size_t i=0;i<cmd.size();i++){
		if(i) wcmd+=L' ';
		wcmd+=L"\""+Utf8ToWstring(cmd[i])+L"\"";
	}
	if(wcmd.size()>30000){
		//转@argfile
		std::string argfile=ver_dir+"/.agcl_args.txt";
		std::ofstream fout(argfile);
		//注意:argfile里每个参数单独一行,不需要引号,带空格的参数用引号包
		for(size_t i=1;i<cmd.size();i++){
			std::string a=cmd[i];
			if(a.find(' ')!=std::string::npos||a.find('\t')!=std::string::npos) a="\""+a+"\"";
			fout<<a<<"\n";
		}
		fout.close();
		wcmd=L"\""+Utf8ToWstring(cmd[0])+L"\" @\""+Utf8ToWstring(argfile)+L"\"";
	}
	//用CREATE_NEW_CONSOLE让游戏有独立控制台;或CREATE_NO_WINDOW让游戏无控制台
	DWORD flags=CREATE_NEW_CONSOLE;
	std::wstring wgame_dir=Utf8ToWstring(game_dir);
	STARTUPINFOW si;
	ZeroMemory(&si,sizeof(si));
	si.cb=sizeof(si);
	PROCESS_INFORMATION pi;
	std::vector<wchar_t> buf(wcmd.begin(),wcmd.end()); buf.push_back(0);
	BOOL ok=CreateProcessW(nullptr,buf.data(),nullptr,nullptr,FALSE,flags,nullptr,wgame_dir.c_str(),&si,&pi);
	if(!ok){
		Spr(launch_fail_pre+std::to_string(GetLastError()));
		return;
	}
	//设置优先级
	std::string thread=GetEffOpt("thread",ver).value_or("");
	DWORD prio=NORMAL_PRIORITY_CLASS;
	if(thread=="1") prio=IDLE_PRIORITY_CLASS;
	else if(thread=="2") prio=BELOW_NORMAL_PRIORITY_CLASS;
	else if(thread=="4") prio=ABOVE_NORMAL_PRIORITY_CLASS;
	else if(thread=="5") prio=HIGH_PRIORITY_CLASS;
	SetPriorityClass(pi.hProcess,prio);
	CloseHandle(pi.hProcess);
	CloseHandle(pi.hThread);
	Spr(launch_ok);
}
std::string StCvt(const std::string &s){return pystring::lower(s);}
//主命令编号,加命令时这里和下面的switch要同步改
const std::map<std::string_view,short> MAIN_CMD={{"help",-1},{"q",-2},{"show",-3},{"dir",-4},{"set",1},{"java",2},{"game",3},{"github",32767},{"uninst",-32768},{"uninstall",-32768}};
short StMain(const std::string &s){
	auto it=MAIN_CMD.find(s);
	return it==MAIN_CMD.end()?0:it->second;
}
void SetPr(const std::string &key,const std::string &ver){
	auto val=GetEffOpt(key,ver);
	if(val) Spr(key+" = "+*val);
	else Spr(key+": "+unknown_set);
	return;
}
//set界面编号
short StSet(const std::string &s){
	std::string t=StCvt(s);
	short tmp=StMain(t);
	if(tmp<=0) return tmp;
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
//版本管理界面编号:先查StSet,再查del/rename
short StVer(const std::string &s){
	short tmp=StSet(s);
	if(tmp!=0) return tmp;
	std::string t=StCvt(s);
	if(t=="del") return 11;
	if(t=="rename") return 12;
	if(t=="launch") return 13;
	return 0;
}
//Java管理编号
short StJava(const std::string &s){
	std::string t=StCvt(s);
	short tmp=StMain(t);
	if(tmp<=0) return tmp;
	if(t=="srch") return 1;
	if(t=="rm") return 2;
	if(t=="add") return 3;
	if(t=="use") return 4;
	return 0;
}
//设置并提示结果
void SetSave(const std::string &key,const std::string &val,const std::string &ver){
	auto r=Remain(ver)?SetVerOpt(key,val,ver):SetOpt(key,val);
	if(r) Spr(save_ok);
	else Spr(save_fail+r.error());
}
//进入子界面
void Submode(const std::string &run,const std::vector<std::string> &args,std::function<bool(const std::vector<std::string>&)> handler){
	if(args.size()==1){
		while(true){
			std::string subline;
			if(!Ipt(subline,run)){
				Spr(byebye);
				exit(0);
			}
			std::vector<std::string> subin;
			if(!ParseLine(subline,subin)){
				Spr(quote_error);
				continue;
			}
			if(subin.empty()) continue;
			if(handler(subin)) break;
		}
	}
	else{
		std::vector<std::string> rest(args.begin()+1,args.end());
		if(handler(rest)) Spr(waste);
	}
}
//set操作(True退出)
bool DoSet(const std::vector<std::string> &args,const std::string &ver){
	if(args.empty()) return false;
	short cmd=StSet(StCvt(args[0]));
	if(args.size()==1&&cmd>0){
		if(!Remain(ver)) Spr(missing_par);
		else{
			auto r=EraseVerOpt(StCvt(args[0]),ver);
			if(r) Spr(save_ok);
			else Spr(save_fail+r.error());
		}
		return false;
	}
	bool will_exit=false;
	std::string key="",val="";
	switch(cmd){
		default:Spr(args[0]+": "+unknown_set);break;
		case -1:Spr(help_1);break;//help
		case -2:{//q
			Spr((ver==""?back_main:back_game));
			will_exit=true;
			break;
		}
		case -3:{//show
			if(args.size()==1){
				SetPr("verdiv",ver);
				SetPr("thread",ver);
				SetPr("winsz",ver);
				SetPr("fileck",ver);
				SetPr("memuse",ver);
				SetPr("memmgr",ver);
				SetPr("memopt",ver);
				SetPr("args",ver);
			}
			else{
				size_t end_point=args.size()-1;
				for(size_t i=1;i<=end_point;i++) SetPr(StCvt(args[i]),ver);
			}
			break;
		}
		case -4:{//dir
			if(ver==""){
				if(args.size()>1) Spr(too_many_par);
				else if(!Dir(DIR+"/"+CONF_DIR)) Spr(dir_fail);
			}
			else{
				std::string verdiv=GetEffOpt("verdiv",ver).value_or("");
				std::string base=(verdiv=="1")?(DIR+"/.minecraft/versions/"+ver):(DIR+"/.minecraft");
				if(args.size()==1){if(!Dir(base)) Spr(dir_fail);}
				else if(args.size()==2){
					std::string t=StCvt(args[1]);
					if(t=="m"||t=="mod"||t=="mods") base+="/mods";
					else if(t=="r"||t=="res"||t=="resource"||t=="resourcepack"||t=="resourcepacks") base+="/resourcepacks";
					else if(t=="w"||t=="world"||t=="worlds"||t=="save"||t=="saves") base+="/saves";
					else if(t=="s"||t=="shader"||t=="shaders") base+="/shaders";
					else{Spr(error_par);break;}
					std::error_code ec;
					fs::create_directories(base,ec);
					if(!Dir(base)) Spr(dir_fail);
				}
				else Spr(too_many_par);
			}
			break;
		}
		case 1:case 4:case 7:{//verdiv,fileck,memopt
			if(args.size()==2){
				if(args[1].size()==1&&(args[1][0]=='0'||args[1][0]=='1')){
					key=StCvt(args[0]);
					val=args[1];
				}
				else Spr(error_par);
			}
			else Spr(too_many_par);
			break;
		}
		case 2:{//thread
			if(args.size()==2){
				if(args[1].size()==1&&args[1][0]>='1'&&args[1][0]<='5'){
					key="thread";
					val=args[1];
				}
				else Spr(error_par);
			}
			else Spr(too_many_par);
			break;
		}
		case 3:{//winsz
			//调整Minecraft窗口大小
			//m最小,M最大,F/f全屏,D/d默认,123x123自定义
			if(args.size()==2){
				const std::string *report=nullptr;
				if(args[1].size()==1){//单字母
					switch(args[1][0]){
						default:report=&error_par;break;
						case 'm':val="m";break;
						case 'M':val="M";break;
						case 'F':case 'f':val="F";break;
						case 'D':case 'd':val="d";break;
					}
				}
				else{//数字x数字
					//检查是否合法
					int locatex=-1,strsize=int(args[1].size()),locate1=-1,locate2=-1;
					if(strsize>11) report=&error_par;
					else{
						for(int i=0;i<strsize;i++){//确保只有数字和x
							char tmp=args[1][i];
							if(tmp=='x'||tmp=='X'){
								if(locatex!=-1){
									report=&too_many_x;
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
								report=&error_par;
								break;
							}
						}
					}
					if(!report&&(locatex==-1||locate1==-1||locate2==-1)) report=&error_par;
					else if(!report&&(args[1][locate1]=='0'||args[1][locate2]=='0')) report=&leading_zero;
					else if(!report){//拆分
						int winx=0,winy=0,scrx=GetSystemMetrics(SM_CXSCREEN),scry=GetSystemMetrics(SM_CYSCREEN);
						auto res1=std::from_chars(args[1].data()+locate1,args[1].data()+locatex,winx);
						auto res2=std::from_chars(args[1].data()+locate2,args[1].data()+strsize,winy);
						if(res1.ec!=std::errc()||res2.ec!=std::errc()) report=&error_par;
						else if(winx>32767||winy>32767) report=&too_large_num;
						else{
							if(winx>scrx||winy>scry) report=&out_of_scr;
							val=args[1];//警告但保存
							val[locatex]='x';
						}
					}
				}
				if(report) Spr(*report);
				if(report==nullptr||report==&out_of_scr) key="winsz";//警告但保存了val也会传入设置
			}
			else Spr(too_many_par);
			break;
		}
		case 5:{//memuse
			if(args.size()==2){
				int strsize=int(args[1].size());
				if(strsize==1){
					if(args[1][0]=='a'||args[1][0]=='A'){key="memuse";val="auto";}
					else Spr(error_par);
				}
				else if(strsize>10) Spr(error_par);
				else if(args[1][strsize-1]=='m'||args[1][strsize-1]=='M'||args[1][strsize-1]=='g'||args[1][strsize-1]=='G'){
					char tmp=args[1][strsize-1];
					if(tmp=='m') tmp='M';
					if(tmp=='g') tmp='G';
					int lim=(tmp=='G')?32:32767;
					std::string output=args[1];
					output[strsize-1]=tmp;
					bool validpar=true;
					long long num=args[1][0]-'0';
					if(num<0||num>9){Spr(error_par);validpar=false;}
					else if(num==0){Spr(leading_zero);validpar=false;}
					if(validpar) for(int i=1;i<strsize-1;i++){
						if(!isdigit(static_cast<unsigned char>(args[1][i]))){validpar=false;break;}
						num=num*10+(args[1][i]-'0');
						if(num>lim){validpar=false;break;}
					}
					if(validpar){
						if(num>lim){validpar=false;Spr(too_large_num);}
						else{key="memuse";val=output;}
					}
				}
				else Spr(error_par);
			}
			else Spr(too_many_par);
			break;
		}
		case 6:{//memmgr
			if(args.size()==2){
				std::string tmp=StCvt(args[1]);
				if(tmp.empty()){Spr(error_par);break;}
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
				if(!tmp.empty()) Spr(error_par);
			}
			else Spr(too_many_par);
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
			else if(joined.contains('\n')||joined.contains('\r')) Spr(error_par);
			else{
				key="args";
				val=joined;
			}
			break;
		}
	}
	if(!key.empty()) SetSave(key,val,ver);
	return will_exit;
}
//版本管理操作(true退出)
bool DoVer(const std::string &ver,const std::vector<std::string> &args){
	if(args.empty()) return false;
	bool will_exit=false;
	switch(StVer(args[0])){
		default:Spr(args[0]+": "+unknown_ver);break;
		case -1:Spr(help_ver);break;
		case -2:case -3:case -4:case 1:case 2:case 3:case 4:case 5:case 6:case 7:case 8:will_exit=DoSet(args,ver);break;
		case 11:{//del
			if(args.size()!=1){
				Spr(too_many_par);
				break;
			}
			Spr(del_con+_games+ver+del_firm);
			std::string ans;
			if(!Ipt(ans,"")){
				Spr(byebye);
				Exit0();
			}
			if(ans=="y"||ans=="Y"){
				std::error_code ec;
				fs::remove_all(".minecraft/versions/"+ver,ec);
				if(ec){
					Spr(save_fail+std::to_string(ec.value()));
					break;
				}
				fs::remove(GAME_DIR+"/"+ver+".json",ec);
				games=ScanGames();
				Spr(_del+_games+": "+ver);
				will_exit=true;
			}
			else Spr(del_cancel);
			break;
		}
		case 12:{//rename
			if(args.size()!=2){
				Spr(error_par);
				break;
			}
			std::string oldname=ver;
			std::string newname=args[1];
			if(newname.empty()||newname.find('/')!=std::string::npos||newname.find('\\')!=std::string::npos){
				Spr(error_par);
				break;
			}
			std::error_code ec;
			std::string old_dir=".minecraft/versions/"+oldname;
			std::string new_dir=".minecraft/versions/"+newname;
			if(fs::exists(new_dir,ec)){
				Spr(rename_exists);
				break;
			}
			//先在旧目录内改jar/json文件名,最后改目录名,任何一步失败按逆序回滚
			bool has_jar=fs::is_regular_file(old_dir+"/"+oldname+".jar",ec);
			bool has_json=fs::is_regular_file(old_dir+"/"+oldname+".json",ec);
			std::vector<std::pair<std::string,std::string>> done;//(from, to)
			auto try_rename=[&](const std::string &from,const std::string &to)->bool{
				std::error_code e;
				fs::rename(from,to,e);
				if(e) return false;
				done.emplace_back(from,to);
				return true;
			};
			auto rollback=[&](){
				for(auto it=done.rbegin();it!=done.rend();++it){
					std::error_code e;
					fs::rename(it->second,it->first,e);
				}
			};
			bool ok=true;
			if(ok&&has_jar&&!try_rename(old_dir+"/"+oldname+".jar",old_dir+"/"+newname+".jar")) ok=false;
			if(ok&&has_json&&!try_rename(old_dir+"/"+oldname+".json",old_dir+"/"+newname+".json")) ok=false;
			if(ok&&!try_rename(old_dir,new_dir)) ok=false;
			if(!ok){
				rollback();
				Spr(save_fail+new_dir);
				break;
			}
			//更新json的id字段(用新路径)
			try{
				std::string jpath=new_dir+"/"+newname+".json";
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
			//重命名options.d里的配置(失败不影响版本可用,只丢独立配置)
			if(fs::exists(GAME_DIR+"/"+oldname+".json",ec)) fs::rename(GAME_DIR+"/"+oldname+".json",GAME_DIR+"/"+newname+".json",ec);
			games=ScanGames();
			Spr(rename_ok);
			will_exit=true;
			break;
		}
		case 13:Launch(ver);break;
	}
	return will_exit;
}
//游戏操作
bool DoGame(const std::vector<std::string> &args){
	if(args.empty()) return false;
	bool will_exit=false;
	std::string t=StCvt(args[0]);
	if(args[0][0]=='/'){
		//合法审查
		std::string pattern=args[0].substr(1);
		const std::string ILLEGAL="\\/<>:\"|";
		if(pattern.contains('*')||pattern.contains('?')){
			if(pattern.find_first_of(ILLEGAL)!=std::string::npos){Spr(error_name);return false;}
			//刷新,避免用户手动拖入新版本后匹配不到
			games=ScanGames();
			//匹配版本
			std::vector<std::string> matched;
			for(auto &g:games) if(WildcardMatch(pattern,g.name)) matched.push_back(g.name);
			if(matched.empty()) Spr(game_invalid);
			else if(matched.size()==1){
				std::string ver=matched[0];
				LoadVer(ver);
				Submode("ver "+ver,args,[&](const std::vector<std::string> &a){return DoVer(ver,a);});
				ver_config=json::object();
			}
			else{
				Spr(_match_many);
				for(auto &name:matched) Spr("	"+name);
				Spr(_more_exactly);
			}
		}
		else{
			std::string ver;
			if(args[0].find_first_of(ILLEGAL,1)!=std::string::npos) ver="";
			else ver=args[0].substr(1);
			if(!Remain(ver)||ver[0]=='.') Spr(error_name);
			else{
				LoadVer(ver);
				Submode("ver "+ver,args,[&](const std::vector<std::string> &a){return DoVer(ver,a);});
				ver_config=json::object();
			}
		}
	}
	else if(t=="show"){
		games=ScanGames();
		if(games.empty()){
			Spr(game_empty);
			return false;
		}
		for(size_t i=0;i<games.size();i++) Spr(games[i].name+" ("+_ver+": "+games[i].ver+')');
	}
	else if(t=="help") Spr(help_3);
	else if(t=="q"){Spr(back_main);will_exit=true;}
	else if(t=="dir"){if(!Dir(DIR+"/.minecraft")) Spr(dir_fail);}
	else if(t.starts_with("get")){
		if(t.size()>3){//搜索版本
			char sub=t[3];
			if(sub=='f') ShowFools();//getf离线
			else if(sub=='r'||sub=='s'||sub=='a'){
				auto r=GetManifest();
				if(!r) Spr(version_manifest_fail+r.error());
				else if(sub=='r') ShowReleases(r->get());
				else if(sub=='a') ShowAncients(r->get());
				else{//sub=='s'
					if(args.size()<2) Spr(gets_need_arg);
					else ShowSnapshots(args[1],r->get());
				}
			}
			else Spr(unknown_get);
		}
		else{//下载版本
			if(args.size()!=2) Spr(args.size()<2?missing_par:too_many_par);
			else DownloadVersion(args[1]);
		}
	}
	else Spr(args[0]+": "+unknown_game);
	return will_exit;
}
bool DoJava(const std::vector<std::string> &args){//更正-6~10
	if(args.empty()) return false;
	if(!java_data.contains("list")||!java_data["list"].is_array()){
		Spr(java_fail);
		return false;
	}
	auto &list=java_data["list"];
	bool will_exit=false;
	switch(StJava(args[0])){
		default:Spr(args[0]+": "+unknown_java);break;
		case -1:Spr(help_2);break;//help
		case -2:{
			Spr(back_main);
			will_exit=true;
			break;
		}
		case -3:{//列出java
			if(list.empty()) Spr(java_empty);
			else{
				std::string use=java_data.value("use","auto");
				for(size_t i=0;i<list.size();i++){
					std::string p=list[i].value("path","");
					std::string v=list[i].value("version","");
					Spr(std::to_string(i)+": Java "+(v.empty()?"?":v)+((use==p)?" [#] ":" ")+p);
				}
			}
			break;
		}
		case -4:{
			Spr(java_dir);
			break;
		}
		case 1:{//搜索java
			SYNC_RESULT r;
			if(!SyncJava(r,false)) Spr(java_fail);
			else{
				bool d=r.added+r.removed;
				if(d&&!SaveJava()) Spr(save_fail);
				else{
					if(!d) Spr(java_same);
					else{
						if(r.added) Spr(_add+std::to_string(r.added)+_java);
						if(r.removed) Spr(_del+_invalid+std::to_string(r.removed)+_java);
					}
				}
			}
			break;
		}
		case 2:{//移除java
			if(args.size()!=2) Spr(args.size()<2?missing_par:too_many_par);
			else{
				int idx=-1;
				if(!ParseIndex(args[1],idx,(int)list.size())) Spr(error_par);
				else{
					std::string p=list[idx].value("path","");
					Spr(java_rmv_con+p+del_firm);
					std::string ans;
					if(!Ipt(ans,"")){
						Spr(byebye);
						exit(0);
					}
					if(ans=="y"||ans=="Y"){
						list.erase(list.begin()+idx);
						//删的是use指向的,重置为auto
						if(java_data.value("use","auto")==p) java_data["use"]="auto";
						if(SaveJava()) Spr(save_ok);
						else Spr(save_fail);
					}
					else Spr(del_cancel);
				}
			}
			break;
		}
		case 3:{//添加java
			if(args.size()!=2) Spr(args.size()<2?missing_par:too_many_par);
			else{
				std::vector<std::string> expanded=ExpandWildcardPath(args[1]);
				if(expanded.empty()){Spr(java_invalid);break;}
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
					if(!CheckJavaRuns(p,ver)) continue;//不是有效java,跳过
					if(std::ranges::contains(list,p,[](const json &item){return item.value("path","");})) continue;
					json entry=json::object();
					entry["path"]=p;
					entry["version"]=ver;
					entry["arch"]="";
					list.push_back(entry);
					added++;
				}
				if(added){
					if(SaveJava()) Spr(_add+std::to_string(added)+_java);
					else Spr(save_fail);
				}
				else Spr(java_invalid);
			}
			break;
		}
		case 4:{//use
			if(args.size()!=2) Spr(args.size()<2?missing_par:too_many_par);
			else{
				std::string tmp=StCvt(args[1]);
				if(tmp=="a"||tmp=="auto"){
					java_data["use"]="auto";
					if(SaveJava()) Spr(java_use_auto);
					else Spr(save_fail);
				}
				else{
					int idx=-1;
					if(!ParseIndex(args[1],idx,(int)list.size())) Spr(error_par);
					else{
						java_data["use"]=list[idx].value("path","");
						if(SaveJava()) Spr(java_use_ok);
						else Spr(save_fail);
					}
				}
			}
			break;
		}
	}
	return will_exit;
}
//卸载
void Uninst(){
	Spr(uninst_confirm);
	std::string tmp;
	if(!Ipt(tmp,"")){Spr(byebye);exit(0);}
	if(tmp!="Y"&&tmp!="y"){Spr(uninst_cancel);return;}
	Spr(uninst_deldata);
	if(!Ipt(tmp,"")){Spr(byebye);exit(0);}
	fputs((uninst_fake+" .agcl ...").c_str(),stdout);
	fflush(stdout);
	Sleep(500);
	Spr("OK");
	Sleep(300);
	if(tmp=="y"||tmp=="Y"){
		fputs((uninst_fake+" .minecraft ...").c_str(),stdout);
		fflush(stdout);
		Sleep(1000);
		Spr("OK");
	}
	Sleep(800);
	if(!Web(RICKROLL)) Spr(uninst_fail+web_fail+RICKROLL);
	Spr(uninst_trick);
	return;
}
//
//
//
//----------主函数----------
int main(){
	SetConsoleOutputCP(CP_UTF8);
	SetConsoleCP(CP_UTF8);
	Spr(init_start);
	if(!Init()) Exit0();
	Spr(init_ok);
	Spr(game_start);
	games=ScanGames();
	if(games.empty()) Spr(game_empty);
	else Spr(game_ok);
	Spr(java_start);
	LoadOptions();
	LoadJava();
	SYNC_RESULT jr;
	if(!SyncJava(jr,true)) Spr(java_fail);
	else{
		Spr(java_ok);
		unsigned short more=jr.added,less=jr.removed;
		if(less) Spr(_clean+std::to_string(less)+_java+" ("+_invalid+')');
		if(more) Spr(_new+std::to_string(more)+_java);
		if(less+more==0) Spr(java_same);
		if(more+less&&!SaveJava()) Spr(save_fail);
	}
	Spr(manifest_start);
	if(GetManifest()) Spr(manifest_ok);
	else Spr(manifest_fail);
	Spr(welcome_text);
	while(true){
		std::string line;
		if(!Ipt(line,"")){
			Spr(byebye);
			return 0;
		}
		std::vector<std::string> in;
		if(!ParseLine(line,in)){
			Spr(quote_error);
			continue;
		}
		if(in.empty()) continue;
		
		switch(StMain(in[0])){
			default:Spr(in[0]+": "+unknown_cmd);break;
			case -1:Spr(help_0);break;
			case -2:{Spr(byebye);return 0;}
			case -3:{Spr(main_show);break;}
			case -4:if(!Dir(DIR)){Spr(dir_fail);}break;
			case 1:Submode("set",in,[](const std::vector<std::string> &a){return DoSet(a,"");});break;
			case 2:Submode("java",in,[](const std::vector<std::string> &a){return DoJava(a);});break;
			case 3:Submode("game",in,[](const std::vector<std::string> &a){return DoGame(a);});break;
			case 32767:if(!Web(GITHUB)){Spr(web_fail+GITHUB);}break;
			case -32768:Uninst();break;
		}
	}
	return 0;
}
