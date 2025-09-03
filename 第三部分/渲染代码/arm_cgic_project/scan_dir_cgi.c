#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <stdlib.h>
#include <errno.h>
#include <fcntl.h>
#include <dirent.h>
#include "cgic.h"

int fd;

int filter_func(const struct dirent *entry) {
    // 这里可以根据需求编写过滤条件
    if (strcmp(".", entry->d_name) == 0 || strcmp("..", entry->d_name) == 0) {
        return 0;   // 返回非零值将被视为不符合过滤条件
    } else {
        return 1;   // 返回零值将被视为符合过滤条件
    }
}

int cgiMain()
{
    struct dirent *entry;
    struct dirent **entryList;
    int size;
    char name[32] = {0};

    //size = scandir("../Image", &entryList, filter_func, alphasort);
    size = scandir("/www/Image", &entryList, filter_func, alphasort);
    cgiHeaderContentType("text/html");
    fprintf(cgiOut, "<HTML><HEAD>\n");
    fprintf(cgiOut, "<TITLE>Picture Manage</TITLE></HEAD>\n");
    fprintf(cgiOut, "<BODY>");

#if 1
    for (int i = 0; i < size; i++)
    {
        entry = entryList[i];
        memset(name, 0, sizeof(name));
        strcpy(name, entry->d_name);
        fprintf(cgiOut, "<br>");
        //fprintf(cgiOut, "<img src=../Image/%s width=100 height=200>\n", name);
        fprintf(cgiOut, "<img src=/www/Image/%s width=100 height=200>\n", name);
        fprintf(cgiOut, "</br>");
        fprintf(cgiOut, "<br>");
        fprintf(cgiOut, "<H3>%s</H3>", name);
        fprintf(cgiOut, "</br>");
    }
#endif
    fprintf(cgiOut, "<a href=\"/takePhoto.html\">TakePhoto</a>\n");
    fprintf(cgiOut, "<a href=\"/index.html\">Index</a>\n");
    fprintf(cgiOut, "</BODY>\n");
    fprintf(cgiOut, "</HTML>\n");
    return 0;
}
