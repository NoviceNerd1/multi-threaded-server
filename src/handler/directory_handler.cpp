#include "directory_handler.h"
#include "error_handler.h"
#include <dirent.h>
#include <sstream>
#include <algorithm>
#include <vector>

void DirectoryHandler::handle(const std::string& fs_path, const std::string& uri, Response& res) {
    DIR* dir = opendir(fs_path.c_str());
    if (!dir) {
        ErrorHandler::handle(403, res);
        return;
    }

    std::vector<std::string> entries;
    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        std::string name = entry->d_name;
        if (name == ".") continue;
        if (name == ".." && uri == "/") continue;
        
        if (entry->d_type == DT_DIR) {
            name += "/";
        }
        entries.push_back(name);
    }
    closedir(dir);

    std::sort(entries.begin(), entries.end());

    std::stringstream html;
    html << "<html><head><title>Index of " << uri << "</title></head><body>\n";
    html << "<h1>Index of " << uri << "</h1><hr><pre>\n";

    for (const auto& name : entries) {
        html << "<a href=\"" << name << "\">" << name << "</a>\n";
    }

    html << "</pre><hr></body></html>";

    res.set_status(200);
    res.set_header("Content-Type", "text/html");
    res.set_body(html.str());
}
