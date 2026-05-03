#pragma once
#include "../http/response.h"

class ErrorHandler {
public:
    static void handle(int status_code, Response& res);
};
