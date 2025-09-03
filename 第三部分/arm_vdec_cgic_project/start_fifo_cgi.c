#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#include "cgic.h"

int cgiMain()
{
	cgiHeaderContentType("text/html");
	fprintf(cgiOut, "<HTML><HEAD>\n");
    fprintf(cgiOut, "<TITLE>Start Push</TITLE></HEAD>\n");
    fprintf(cgiOut, "<BODY>");
	fprintf(cgiOut, "<H2>Start Push</H2>");
	fprintf(cgiOut, "<a href=\"/cgi-bin/index_button.cgi\">To Main Page</a>\n");
	fprintf(cgiOut, "</BODY>\n");
    fprintf(cgiOut, "</HTML>\n");
	//write(fd, "1", strlen("1"));
	//close(fd);
	
	return 0;
}	
