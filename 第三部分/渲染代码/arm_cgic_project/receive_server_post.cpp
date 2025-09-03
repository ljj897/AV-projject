#include <iostream>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <string.h>
#include "cgic.h"

using namespace std;

int cgiMain()
{
    cgiHeaderContentType("text/html");
    char username[256];
    char password[256];

    fprintf(cgiOut, "<HTML><HEAD>\n");
    fprintf(cgiOut, "<TITLE>My CGI</TITLE></HEAD>\n");
    fprintf(cgiOut, "<BODY>");

    cgiFormString("username", username, 256);
    cgiFormString("passwd", password, 256);
    fprintf(cgiOut, "<H1>%s</H1>",username);
    fprintf(cgiOut, "<H1>%s</H1>",password);
    fprintf(cgiOut, "</BODY>\n");
    
#if 0
    //printf("Content-Type:text/html;charset=utf-8\r\n\r\n");
    printf("Content-Type:text/html\r\n\r\n");
    printf(getenv("REQUEST_METHOD"));
    // 获取请求的方式
    if (!strcmp(getenv("REQUEST_METHOD"), "GET"))
    {
        // 直接通过环境变量得到get的请求参数
        char *qs = getenv("QUERY_STRING"); // 获取get数据
        sscanf(qs, "username=%[^&]&passwd=%s", username, password);
        printf("<html><head></head><body>username:%s<br/>passwd:%s <font color='red'>hello world</font></body></html>", username, password);
    }

    if (!strcmp(getenv("REQUEST_METHOD"), "POST"))
    {
        /*获取post数据*/
        // post传送的数据在数据流中
        cin >> src;
        sscanf(src, "username=%[^&]&passwd=%s", username, password);
        printf("<html><head></head><body>username:%s<br/>passwd:%s <font color='red'>hello world</font></body></html>", username, password);
    }
#endif

    return 0;
}
