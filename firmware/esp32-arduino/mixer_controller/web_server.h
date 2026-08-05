#pragma once

#include <WebServer.h>

extern WebServer server;

void registerWebRoutes();
void startWebServer();
void handleWebServer();
