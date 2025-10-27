// notes.h
#ifndef NOTES_H
#define NOTES_H

int cmd_add(const char *title, const char *subject, const char *uploader, const char *src_path);
int cmd_list();
int cmd_search(const char *query);
int cmd_download(int id, const char *dest_path);

#endif
