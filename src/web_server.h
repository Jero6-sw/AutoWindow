#ifndef WEB_SERVER_H
#define WEB_SERVER_H

#include <WebServer.h>

// Instance du serveur web AutoWindow (VARIABLE, pas une fonction).
extern WebServer AW_server;

void setupServer();   // endpoints REST + fichiers statiques (LittleFS /www)

#endif
