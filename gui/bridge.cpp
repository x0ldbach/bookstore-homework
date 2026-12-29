// GUI-only entry point. One process owns the database, one login stack per session.
#include <map>
#include <limits>
#include "command.hpp"

using Stack = std::stack<stk_node>;
std::map<std::string, Stack> sessions;

void execute(std::string line) {
    if (line == "state") return;
    if (line == "quit" || line == "exit") {
        while (!stk.empty()) {
            online.erase(online.find(stk.top().user.idx));
            stk.pop();
        }
        return;
    }
    present_book = stk.empty() ? Book{} : get_now_book(stk.top());
    Command cmd;
    if (!stk.empty()) cmd.user = stk.top().user;
    auto input = line;  // parser appends a trailing space to its input.
    parser(input, cmd.token);
    auto &t = cmd.token;
    if (t.empty()) throw Invalid();
    const auto op = t[0];
    // Refresh the grid without adding an extra user command to the audit log.
    if (op == "list") {
        t[0] = "show";
        show_book(cmd);
        return;
    }
    command_log entry{};
    entry.user = cmd.user;
    std::memset(entry.user.password, 0, sizeof entry.user.password);
    if (!entry.user.pri) {
        strcpy(entry.user.userid, "Guest");
        strcpy(entry.user.name, "Guest");
    }
    if (op == "su" || op == "register" || op == "useradd" || op == "passwd")
        line = op + " " + t.at(1) + " [hidden]";
    if (line.size() >= sizeof entry.ch) throw Invalid();
    strcpy(entry.ch, line.c_str());
    if (op == "su") su(cmd);
    else if (op == "logout") logout(cmd);
    else if (op == "register") regis(cmd);
    else if (op == "passwd") passwd(cmd);
    else if (op == "useradd") useradd(cmd);
    else if (op == "delete") del_user(cmd);
    else if (op == "show" && t.size()>1 && t[1]=="finance") show_finance(cmd);
    else if (op == "show") show_book(cmd);
    else if (op == "buy") buy(cmd, entry.sumin, entry.sumout);
    else if (op == "select") select(cmd);
    else if (op == "modify") modify(cmd);
    else if (op == "import") {
        if (t.size()!=3 || transform_to_int(t[1]) > std::numeric_limits<int>::max()-present_book.quantity)
            throw Invalid();
        import(cmd, entry.sumin, entry.sumout);
    }
    else if (line == "log") report_log(cmd);
    else if (line == "report employee") report_employee(cmd);
    else if (line == "report finance") report_finance(cmd);
    else throw Invalid();
    sys_log.add(entry);
}

int main() {
    std::cout << std::fixed << std::setprecision(2);
    if (user_data.size()==0) {
        User root{};
        strcpy(root.userid,"root");
        strcpy(root.password,"sjtu");
        strcpy(root.name,"root");
        root.pri=7;
        add_user(root);
    }
    std::string request;
    while (std::getline(std::cin, request)) {
        auto split = request.find('\t');
        auto id = request.substr(0, split);
        stk.swap(sessions[id]);
        bool ok = true;
        try { execute(request.substr(split+1)); }
        catch (const Invalid &) { ok = false; }
        // The CLI accepts printable ASCII only. A control byte delimits each reply.
        User user = stk.empty() ? User{} : stk.top().user;
        Book book = stk.empty() ? Book{} : get_now_book(stk.top());
        std::cout << '\x1e' << ok << '\t' << user.pri << '\t' << user.userid
                  << '\t' << user.name << '\t' << stk.size() << '\t' << book.ISBN
                  << std::endl;
        stk.swap(sessions[id]);
        if (sessions[id].empty()) sessions.erase(id);
    }
}
