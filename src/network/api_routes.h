#pragma once
#define _HAS_STD_BYTE 0
#include "httpserver.h"

// 注册所有 REST API 路由到 HTTP 服务器
void setupApiRoutes(HttpServer& server);
