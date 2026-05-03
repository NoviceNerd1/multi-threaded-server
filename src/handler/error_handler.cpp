#include "error_handler.h"

void ErrorHandler::handle(int status_code, Response& res) {
    std::string msg;
    if (status_code == 400) msg = "Bad Request";
    else if (status_code == 403) msg = "Forbidden";
    else if (status_code == 404) msg = "Not Found";
    else if (status_code == 500) msg = "Internal Server Error";
    else {
        msg = "Error";
    }

    std::string html = "<html><head><title>" + std::to_string(status_code) + " " + msg + 
                       "</title></head><body><h1>" + std::to_string(status_code) + " " + msg + 
                       "</h1></body></html>";
                       
    res.set_status(status_code, msg);
    res.set_header("Content-Type", "text/html");
    res.set_body(html);
}
