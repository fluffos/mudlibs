#ifndef __HTTP_H__
#define __HTTP_H__

void create();
void Setup();
void eventRead(int fd, string str);
private void eventGetFile(int fd, string file);

#endif /* __HTTP_H__ */
