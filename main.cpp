#include <iostream>
#include <windows.h>
#include <fstream>
#include <map>
#include <string>
#include <vector>
#include <algorithm>

using namespace std;

const int INF = 1000000000;

struct spots {                                  //存各景点
    string code;                     //编号
    string loc;                     //学部
    string name;                    //名称
    string intro;                   //介绍
};

struct roads {                                  //存各条路
    int to;                         //该条路通向哪里
    int length;
    string name;
};

map<string, string> get_text;                   //各菜单文字
map<string, vector<int>> get_divspots;          //学部名称内装该学部所有景点的下标
vector<string> get_PartsNames;                  //学部名称容器
vector<spots> get_spots;                        //所有节点的容器（景点与路口）
vector<vector<roads>> get_road_from;            //邻接表   

vector<int> tourBest, tourCur;
int tourBestLen = 1000000000, tourBestSpots = 0;
int tourCurLen = 0, tourCurSpots = 0;
vector<bool> tourVis;

string name_of_spots(int idx) {
    if (idx < 0 || idx >= (int)get_spots.size()) return "?";
    return get_spots[idx].name;
}

string trim(const string& s) {                              //字符串修剪空字符函数
    size_t b = s.find_first_not_of(" \t\r\n");
    if (b == string::npos) return "";
    size_t e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

bool LoadMenu(const string& name) {                         //打开主菜单文字函数
    ifstream fin(name);
    if (!fin) {
        return false;
    }
    string line;
    int linenumber = 0;
    while (getline(fin, line)) {
        linenumber++;
        string temp = trim(line);
        if (temp.empty() || temp[0] == '#') continue;
        size_t p = temp.find('|');
        if (p == string::npos) {
            cout << "该行没有分隔符" << " " << linenumber << endl;
            continue;
        }
        string key = trim(temp.substr(0, p));
        string content = trim(temp.substr(p + 1));
        get_text[key] = content;
    }
    return true;
}

bool LoadSpots(const string& name) {                   //打开学部选择菜单文字函数
    ifstream fin(name);
    if (!fin) {
        return false;
    }
    string line;
    int linenumber = 0;
    while (getline(fin, line)) {
        linenumber++;
        string temp = trim(line);
        if (temp.empty() || temp[0] == '#') continue;
        size_t p1 = temp.find('|');
        size_t p2 = temp.find('|', p1 + 1);
        size_t p3 = temp.find('|', p2 + 1);
        if ((p1 == string::npos)||(p2 == string::npos)||(p3 == string::npos)) {
            cout << "分隔符有误" << " " << linenumber << endl;
            continue;
        }

        //汉字占的字节与ASCII码的不一样，要注意substr写的边界

        string code = trim(temp.substr(0, p1)); 
        string loc = trim(temp.substr(p1 + 1, p2 - p1 - 1));
        string name = trim(temp.substr(p2 + 1, p3 - p2 - 1));
        string intro = trim(temp.substr(p3 + 1));

        int idx = (int)get_spots.size();
        // 先记下这个景点会被放进 get_spots 的第几位

        spots s;
        s.code = code; s.loc = loc; s.name = name; s.intro = intro;
        get_spots.push_back(s);

        bool exists = false;
        for (size_t i = 0; i < get_PartsNames.size(); ++i) {
            if (get_PartsNames[i] == loc) { exists = true; break; }
        }
        if (!exists) get_PartsNames.push_back(loc);

        get_divspots[loc].push_back(idx);
    }
    return true;
}

int spots_finding(const string& code) {
    for (size_t i = 0; i < get_spots.size(); i++) {
        if (get_spots[i].code == code) {
            return (int)i;
        }
    }
    return -1;
}


//过滤掉所有路口（JXX)

bool isScenic(const string& code) {                   
    return !code.empty() && code[0] != 'J';
}


vector<int> allScenic() {
    vector<int> all;
    for (size_t k = 0; k < get_PartsNames.size(); ++k) {                                //按学部名称遍历
        const vector<int>& list = get_divspots[get_PartsNames[k]];                      //将该学部下所有节点的下标取出放入list中
        for (size_t j = 0; j < list.size(); ++j) {                                      //由list遍历该学部所有节点
            int i = list[j];                                                            //某学部的第几个与其在所有节点的第几个相对应
            if (!isScenic(get_spots[i].code)) continue;                                 //过滤路口
            all.push_back(i);
        }
    }
    return all;
}

int parseSpot(const vector<int>& all, const string& key) {                  //将所有输入都统一换成下标
    if (key.empty()) return -1;

    bool allDigit = true;
    for (size_t t = 0; t < key.size(); ++t) {
        if (key[t] < '0' || key[t] > '9') { allDigit = false; break; }
    }
    if (allDigit) {
        int n = stoi(key);
        if (n >= 1 && n <= (int)all.size()) return all[n - 1];
        return -1;
    }

    int c = spots_finding(key);
    if (c >= 0) {
        for (size_t t = 0; t < all.size(); ++t) if (all[t] == c) return c;
    }
    for (size_t t = 0; t < all.size(); ++t) {
        if (get_spots[all[t]].name == key) return all[t];
    }
    return -1;
}

bool LoadRoads(const string& name) {
    ifstream fin(name);
    if (!fin) {
        return false;
    }
    string line;
    int linenumber = 0;
    while (getline(fin, line)) {
        linenumber++;
        string temp = trim(line);
        if (temp.empty() || temp[0] == '#') continue;
        size_t p1 = temp.find('|');
        size_t p2 = temp.find('|', p1 + 1);
        size_t p3 = temp.find('|', p2 + 1);
        size_t p4 = temp.find('|', p3 + 1);
        if ((p1 == string::npos) || (p2 == string::npos) || (p3 == string::npos) || (p4 == string::npos)) {
            cout << "分隔符有误" << " " << linenumber << endl;
            continue;
        }
        string ids = trim(temp.substr(0, p1));
        string a = trim(temp.substr(p1 + 1, p2 - p1 - 1));
        string b = trim(temp.substr(p2 + 1, p3 - p2 - 1));
        string rlength = trim(temp.substr(p3 + 1, p4 - p3 - 1));
        string rname = trim(temp.substr(p4 + 1));
        int ia = spots_finding(a);
        int ib = spots_finding(b);
        if (ia < 0 || ib < 0) {
            cout << "roads.txt 第 " << linenumber << " 行代号不存在，已跳过" << endl;
            continue;
        }
        int L = stoi(rlength);
        if (L <= 0) continue;
        roads r1; r1.to = ib; r1.length = L; r1.name = rname;
        roads r2; r2.to = ia; r2.length = L; r2.name = rname;
        get_road_from[ia].push_back(r1);
        get_road_from[ib].push_back(r2);
        //同一条路存两遍，使路可往返
    }
    return true;
}


string T(const string & key) {                          //字典键名读入并输出函数
    if (get_text.count(key) > 0) {
        return get_text[key];
    }
    return key;
}

void print_menu() {                                     //打印主菜单函数
    cout << "=====" << T("MENU_TITLE") << "=====" << endl;
    cout << T("MENU_ITEM_1") << endl;
    cout << T("MENU_ITEM_2") << endl;
    cout << T("MENU_ITEM_3") << endl;
    cout << T("MENU_ITEM_4") << endl;
    cout << T("MENU_ITEM_5") << endl;
    cout << T("MENU_ITEM_0") << endl;
    cout << "===== Made by YJW =====" << endl;
    cout << T("MENU_PROMPT");
}




int print_parts_choice() {                              //打印学部选择菜单并获取输入函数
    string cmd1;
    while (true) {
        cout << "=============================" << endl;
        cout << T("PARTS_OPTION_TITLE") << endl;
        for (int i = 0; i < get_PartsNames.size(); i++) {
            cout << i + 1 << "." << get_PartsNames[i] << endl;
        }
        cout << "0." << T("PARTS_OPTION_OPTION_0") << endl;
        cout << T("MENU_PROMPT");
        if (!getline(cin, cmd1)) return -1;
        cmd1 = trim(cmd1);
        if (cmd1 == "0") {
            return -1;
        }
        else if ((cmd1.size() == 1) && (cmd1[0] - '0' >= 1) && (cmd1[0] - '3' <= 0)) {
            int choice = cmd1[0] - '0';
            return (choice - 1);
        }
        cout << T("MSG_INVALID") << endl;
    }
}

void print_spots() {                                              //全部景点打印
    for (size_t k = 0; k < get_PartsNames.size(); k++) {            //遍历全部学部
        string div = get_PartsNames[k];
        cout << "========" << div << "========" << endl;
        vector<int> list = get_divspots[div];                       //单学部内循环，将某学部的第几个和其在所有节点中的第一个分别打印出来
        for (size_t j = 0; j < list.size(); ++j) {
            int i = list[j];
            if (isScenic(get_spots[i].code)) cout << "  " << get_spots[i].code << "  " << get_spots[i].name << endl;
        }
    }
}

//这个函数接收由算法找出来的最短路径所需经过的所有节点，再通过这个函数算出每两个节点中的最短路径
//用于输出：走了哪条路，长度是多少，而Dijkstra主要是找出能凑成最短路径所经过的所有节点
string roadBetween(int a, int b, int& len) {      // 取 a→b 那条边（平行边取最短）
    string best = "";                               
    len = -1;                                       //-1的时候还没找到
    const vector<roads>& rs = get_road_from[a];         //找从a出发的所有边
    for (size_t e = 0; e < rs.size(); ++e) {
        if (rs[e].to != b) continue;                    //终点不是到b终点的要跳过
        if (len < 0 || rs[e].length < len) {            
            len = rs[e].length;                         //第一条先存着，遇见比他更短的就更新
            best = rs[e].name;
        }
    }
    return best;
}

bool shortest_path(int s, int t, vector<int>& path, int& total, bool verbose) {
    int n = (int)get_spots.size();              //找出总节点

    vector<int> dist(n, INF);                   //dist初始化，最开始默认从起点到所有地方的距离均为无穷大
    vector<int> prev(n, -1);                    //找到某条路径的起点，跟随dist变化而改变，初始化为-1，没走的不存在起点
    vector<bool> visited(n, false);             //标记已经选到的点，初始化为都没有到过

    dist[s] = 0;                                //起点到自己单独写出来，是0米

    if (verbose) {
        cout << "\n【算法过程】" << get_spots[s].code << " → " << get_spots[t].code
            << "，共 " << n << " 个节点" << endl << endl;
    }

    for (int k = 0; k < n; ++k) {                       //主循环：有走完所有景点的可能，故至多循环n次，找完了在下面break出去
        // 1) 在没确定的点里挑 dist 最小的
        int u = -1;                                     //选定的景点编号，最开始初始化为-1（没有）
        for (int i = 0; i < n; ++i) {                   //遍历所有景点
            if (visited[i]) continue;                   //之前找过的就不用
            if (u == -1 || dist[i] < dist[u]) u = i;    //找到的第一个可用点先留着，用第一个可用点与后面的比，找到距离比较短的，更新
        }

        if (dist[u] == INF) break;           
        //全部找完了，距离依然是默认的无穷，即没找到连通的点，就退出

        visited[u] = true;                  
        //标记选中的点

        if (verbose) {
            cout << "第 " << (k + 1) << " 轮：选中 "
                << get_spots[u].code << " " << get_spots[u].name
                << "（dist = " << dist[u] << "）" << endl;
        }

        // 2) 一旦选到了终点就可以停止了
        if (u == t) {
            if (verbose) cout << "      已确定终点，提前结束" << endl;
            break;
        }

        // 3) 选路
        const vector<roads>& rs = get_road_from[u];                     //由邻接表找出与当前选中点相连的路
        int updated = 0;                                                //记录运算次数，打印算法过程时用
        for (size_t e = 0; e < rs.size(); ++e) {
            int v = rs[e].to;                                           //找到这条路指向的终点(v)
            if (visited[v]) continue;                                   //标记过的就跳过
            // 算"经 u 过去要多远"：dist[u] 是从起点到 u 的距离，加上这条边就是到 v 的
            // 拿它跟表里 v 现在的数字比，更小就换掉
            if (dist[u] + rs[e].length < dist[v]) {                     
                if (verbose) {
                    string oldVal = (dist[v] == INF) ? string("∞") : to_string(dist[v]);    //如果是INF就显示为无穷
                    cout << "      选路：" << get_spots[v].code << " = "               
                        << (dist[u] + rs[e].length) << "（原 " << oldVal << "）"
                        << "   经 " << rs[e].name << endl;
                }
                dist[v] = dist[u] + rs[e].length;                   //更新路程
                prev[v] = u;                                       
                ++updated;
            }
        }
        if (verbose && updated == 0) cout << "      本轮无更新" << endl;             
        //没有更新的时候打印
    }

    if (dist[t] == INF) {                                                   //如果算完之后距离依然是默认的无穷，即从起点找不到终点，就要打印并return结束
        if (verbose) cout << "\n【结果】终点不可达" << endl;
        return false;
    }

    total = dist[t];                    
    //算完之后的距离赋给total用于输出

    path.clear();
    for (int cur = t; cur != -1; cur = prev[cur]) path.push_back(cur);      
    reverse(path.begin(), path.end());              
    //这里是用prev从终点的上一个节点一直往前遍历路径直到起点之前，与实际是反的，故需要reverse保证正确的顺序

    if (verbose) {
        cout << "\n【结果】最短距离 " << total << " 米，共 "
            << path.size() << " 个节点" << endl;
    }

    return true;                                        
    //函数能走到这里则Dijkstra算法已算完，返回true
}


void dfsTour(int u) {                                   //推荐路线中的核心算法
    if (tourCurSpots > tourBestSpots ||
        (tourCurSpots == tourBestSpots && tourCurLen < tourBestLen)) {
        tourBest = tourCur;
        tourBestLen = tourCurLen;
        tourBestSpots = tourCurSpots;
    }
    //这里是需要继续算的条件：1.能找到比best更多的地方：更新
    //2.如果景点数相同，但是能走的距离更短：更新

    const vector<roads>& rs = get_road_from[u];             //正式开始算，先由邻接表找出与当前位置相接的路
    for (size_t e = 0; e < rs.size(); ++e) {
        int v = rs[e].to;                                   //由每条路能到的的终点v，如果没有去过，可继续
        if (tourVis[v]) continue;

        bool sc = isScenic(get_spots[v].code);              //过滤掉终点是路口的地方（与Dijkstra不同的是，这里一定要以景点为结）

        tourVis[v] = true;
        tourCur.push_back(v);
        tourCurLen += rs[e].length;
        if (sc) tourCurSpots++;
                                                            //更新状况：从u当前点走到了选定的v
        dfsTour(v);                                         //递归，再由v为起点开始一直走下去

        if (sc) tourCurSpots--;                             //单次走完之后要回滚，否则最优解的边会因被访问过而被跳过
        tourCurLen -= rs[e].length;
        tourCur.pop_back();
        tourVis[v] = false;
    }
}

bool recommendTour(int start, vector<int>& path, int& total, int& spotCount) {          //推荐路径的接口
    int n = (int)get_spots.size();

    tourVis.assign(n, false);   
    tourBest.clear();
    tourCur.clear();
    tourBestLen = 1000000000;
    tourBestSpots = 0;
    tourCurLen = 0;
    tourCurSpots = isScenic(get_spots[start].code) ? 1 : 0;                 //初始化所有要用的成员

    tourVis[start] = true;                  //起点标记为去过了
    tourCur.push_back(start);               //将起点记为现在在的地方
    dfsTour(start);                         //从起点调用算法开始穷举

    if (tourBest.empty()) return false;

    path = tourBest;
    total = tourBestLen;
    spotCount = tourBestSpots;
    return true;
}


void searchSpots(const string& key) {
    if (key.empty()) {
        cout << "关键字不能为空。" << endl;
        return;
    }

    vector<int> all = allScenic();
    int found = 0;                                            
    //先将所有景点的下标返回

    cout << "\n包含「" << key << "」的景点：" << endl;

    for (size_t k = 0; k < all.size(); ++k) {
        int i = all[k];
        bool inName = get_spots[i].name.find(key) != string::npos;
        //查找名称：遍历每一个景点的名称，寻找key
        bool inCode = get_spots[i].code.find(key) != string::npos;
        //遍历编号
        if (!inName && !inCode) continue;

        ++found;
        cout << "  " << get_spots[i].code << "  " << get_spots[i].name
            << "（" << get_spots[i].loc << "）" << endl;
    }

    if (found == 0) cout << "  没有匹配的景点。" << endl;
    else cout << "\n共找到 " << found << " 个。" << endl;
}

int main() {
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
    if (!LoadMenu("data/strings.txt")) {               
        cout << "找不到strings" << endl;
        return 1;
    }
    if (!LoadSpots("data/spots.txt")) {                      
        cout << "找不到spots" << endl;
        return 1;
    }
    //cout << "已加载 " << get_text.size() << " 条" << endl;
    get_road_from.assign(get_spots.size(), vector<roads>());
    if (!LoadRoads("data/roads.txt")) {
        cout << "找不到roads" << endl;
        return 1;
    }

    while (true) {
        print_menu();
        string cmd;
        if (!getline(cin, cmd)) break;
        cmd = trim(cmd);
        if (cmd == "0") {
            cout << T("MSG_BYE");
            return 0;
        }
        else if (cmd == "1") {
            int d = print_parts_choice();
            if (d == -1) continue;
            const string& div = get_PartsNames[d];
            cout << "\n===== " << div << " =====" << endl;
            const vector<int>& list = get_divspots[div];
            vector<int> shown;
            //shown装景点（去掉路口），从上到下每遇见景点就将其编号加一，实现连续的序号，同时将输入翻译回所有景点的下标
            for (size_t j = 0; j < list.size(); ++j) {
                int i = list[j];
                if (!isScenic(get_spots[i].code)) continue;
                shown.push_back(i);
                cout << "  " << shown.size() << ". " << get_spots[i].code << "  " << get_spots[i].name << endl;
            }
            cout << "\n请输入景点代号、名称或序号：" << endl;
            string key;
            getline(cin, key);
            key = trim(key);

            int idx = -1;

            bool allDigit = !key.empty();
            for (size_t t = 0; t < key.size(); ++t) {
                if (key[t] < '0' || key[t] > '9') { allDigit = false; break; }
            }

            if (allDigit) {                              //  按序号查找
                int n = stoi(key);
                if (n >= 1 && n <= (int)shown.size()) idx = shown[n - 1];
            }
            if (idx < 0) {                               //  按代号查找
                int c = spots_finding(key);
                for (size_t t = 0; t < shown.size() && c >= 0; ++t) {
                    if (shown[t] == c) { idx = c; break; }
                }
            }
            if (idx < 0) {                               //  按名称查找
                for (size_t t = 0; t < shown.size(); ++t) {
                    if (get_spots[shown[t]].name == key) { idx = shown[t]; break; }
                }
            }
            if (idx < 0) {
                cout << T("MSG_NOT_FOUND") << endl;
                continue;
            }

            cout << "\n==================================" << endl;
            cout << get_spots[idx].code << "  " << get_spots[idx].name << endl;
            cout << "所属学部：" << get_spots[idx].loc << endl;
            cout << "----------------------------------" << endl;
            cout << get_spots[idx].intro << endl;
            cout << "----------------------------------" << endl;
            const vector<roads>& rs = get_road_from[idx];
            cout << "相邻景点（" << rs.size() << " 个）：" << endl;
            for (size_t t = 0; t < rs.size(); ++t) {
                cout << "  → " << get_spots[rs[t].to].code
                    << "  " << get_spots[rs[t].to].name
                    << "   " << rs[t].length << " 米   " << rs[t].name << endl;
            }
            cout << "==================================" << endl;
        }

        else if (cmd == "2") {
            vector<int> all = allScenic();
            print_spots();
            cout << "请选择起点(编号/名称）：\n";
            string start;
            getline(cin, start);
            start = trim(start);
            int s = parseSpot(all, start);
            if (s < 0) {
                cout << T("MSG_NOT_FOUND") << endl;
                continue;
            }
            cout << "请选择终点(编号/名称）：\n";
            string dest;
            getline(cin, dest);
            dest = trim(dest);
            int d = parseSpot(all, dest);
            if (d < 0) {
                cout << T("MSG_NOT_FOUND") << endl;
                continue;
            }
            if (s == d) {
                cout << "起点与终点相同，请重新输入" << endl;
                continue;
            }
            cout << "是否显示算法过程（1:显示 / 0:不显示）：" << endl;
            string sv;
            if (!getline(cin, sv)) break;
            bool verbose = (trim(sv) == "1");
            vector<int> path;
            int total = 0;
            
            if (!shortest_path(s, d, path, total, verbose)) {
                cout << "两点之间不连通。" << endl;
                continue;
            }
            
            cout << "\n========== 最短路线 ==========" << endl;
            for (size_t k = 0; k < path.size(); ++k) {
                cout << get_spots[path[k]].code << "  " << get_spots[path[k]].name << endl;
                if (k + 1 < path.size()) {
                    int segLen = 0;
                    string rn = roadBetween(path[k], path[k + 1], segLen);
                    cout << "     ↓ " << segLen << " 米   " << rn << endl;
                }
            }
            cout << "-------------------------------" << endl;
            cout << "共 " << total << " 米。\n";
            cout << "===============================" << endl;
        }
        else if (cmd == "3") {
            vector<int> all = allScenic();

            cout << "\n可选景点：" << endl;
            for (size_t k = 0; k < all.size(); ++k) {
                cout << "  " << (k + 1) << ". " << get_spots[all[k]].code
                    << "  " << get_spots[all[k]].name << endl;
            }

            cout << "\n请输入起点（序号 / 代号 / 名称）：" << endl;
            string sk;
            getline(cin, sk);
            sk = trim(sk);
            int s = parseSpot(all, sk);
            if (s < 0) {
                cout << T("MSG_NOT_FOUND") << endl;
                continue;
            }

            vector<int> tp;
            int tl = 0, tsc = 0;
            if (!recommendTour(s, tp, tl, tsc)) {
                cout << "没有可推荐的路线。" << endl;
                continue;
            }

            cout << "\n========== 推荐游览路线 ==========" << endl;
            for (size_t k = 0; k < tp.size(); ++k) {
                cout << get_spots[tp[k]].code << "  " << get_spots[tp[k]].name << endl;
                if (k + 1 < tp.size()) {
                    int segLen = 0;
                    string rn = roadBetween(tp[k], tp[k + 1], segLen);
                    cout << "     ↓ " << segLen << " 米   " << rn << endl;
                }
            }
            cout << "-------------------------------" << endl;
            cout << "经过 " << tsc << " 个景点，共 " << tp.size() << " 个节点，总距离 " << tl << " 米" << endl;
            cout << "===============================" << endl;
            }
        else if (cmd == "4") {
            print_spots();
        }
        else if (cmd == "5") {
            cout << "请输入关键字（可用于匹配景点名称或其代号）：" << endl;
            string kw;
            if (!getline(cin, kw)) break;
            searchSpots(trim(kw));
        }
        else if (cmd.empty()) {
        }
        else {
            cout << T("MSG_INVALID") << endl;
        }
    }
}