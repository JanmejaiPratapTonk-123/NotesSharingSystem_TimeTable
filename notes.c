// notes.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#ifdef _WIN32
#include <direct.h>   // for _mkdir on Windows
#else
#include <unistd.h>   // for access() and mkdir() on Linux/macOS
#endif

#define DB_FILE "notes_db.txt"
#define NOTES_DIR "notes"
#define TMPBUF 1024

int ensure_notes_dir() {
    struct stat st = {0};
#ifdef _WIN32
    if (stat(NOTES_DIR, &st) != 0) {
        return _mkdir(NOTES_DIR);
    }
#else
    if (stat(NOTES_DIR, &st) != 0) {
        return mkdir(NOTES_DIR, 0755);
    }
#endif
    return 0;
}


int get_next_id() {
    FILE *f = fopen(DB_FILE, "r");
    if (!f) return 1;
    int id = 0;
    while (!feof(f)) {
        if (fscanf(f, "%d|%*[^|]|%*[^|]|%*[^|]|%*[^\n]\n", &id) == 1) {}
        else break;
    }
    fclose(f);
    return id + 1;
}

void safe_str(const char *s, char *out, int maxlen) {
    int i;
    for (i=0; i<maxlen-1 && s[i]; ++i) {
        if (s[i]=='\n' || s[i]=='\r' || s[i]=='|') out[i] = '_';
        else out[i] = s[i];
    }
    out[i]=0;
}

int copy_file(const char *src, const char *dst) {
    FILE *fs = fopen(src, "rb");
    if (!fs) return -1;
    FILE *fd = fopen(dst, "wb");
    if (!fd) { fclose(fs); return -2; }
    char buf[4096];
    size_t n;
    while ((n = fread(buf,1,sizeof(buf),fs))>0) {
        if (fwrite(buf,1,n,fd) != n) { fclose(fs); fclose(fd); return -3; }
    }
    fclose(fs); fclose(fd);
    return 0;
}

int cmd_add(const char *title, const char *subject, const char *uploader, const char *src_path) {
    if (ensure_notes_dir() != 0) {
        fprintf(stderr, "Could not create notes directory.\n");
        return 1;
    }
    int id = get_next_id();
    time_t t = time(NULL);
    struct tm *tm = localtime(&t);
    char timestr[64];
    strftime(timestr, sizeof(timestr), "%Y%m%d%H%M%S", tm);

    char safe_title[200], safe_subject[200], safe_uploader[200];
    safe_str(title, safe_title, sizeof(safe_title));
    safe_str(subject, safe_subject, sizeof(safe_subject));
    safe_str(uploader, safe_uploader, sizeof(safe_uploader));

    // Build destination path
    char dst[TMPBUF];
    // Extract file extension
    const char *ext = strrchr(src_path, '.');
    if (!ext) {
        fprintf(stderr, "Invalid file: no extension found.\n");
        return 4;
    }

    // Convert extension to lowercase for comparison
    char lower_ext[16];
    int i;
    for (i = 0; ext[i] && i < 15; i++) {
    lower_ext[i] = (ext[i] >= 'A' && ext[i] <= 'Z') ? ext[i] + 32 : ext[i];
    }
    lower_ext[i] = '\0';

    // Allow only specific file types
    if (strcmp(lower_ext, ".pdf") != 0 &&
    strcmp(lower_ext, ".docx") != 0 &&
    strcmp(lower_ext, ".txt") != 0) {
    fprintf(stderr, "Upload failed: only .pdf, .docx, and .txt files are allowed.\n");
    return 4;
    }

    snprintf(dst, sizeof(dst), "%s/%d_%s%s", NOTES_DIR, id, timestr, ext);

    int c = copy_file(src_path, dst);
    if (c != 0) {
        fprintf(stderr, "Failed to copy file (code %d)\n", c);
        return 2;
    }

    FILE *db = fopen(DB_FILE, "a");
    if (!db) {
        fprintf(stderr, "Failed to open DB file.\n");
        return 3;
    }
    // record: id|title|subject|uploader|stored_filename\n
    fprintf(db, "%d|%s|%s|%s|%s\n", id, safe_title, safe_subject, safe_uploader, dst);
    fclose(db);
    printf("Uploaded: id=%d file=%s\n", id, dst);
    return 0;
}

int cmd_list() {
    FILE *db = fopen(DB_FILE, "r");
    if (!db) {
        printf("No notes found.\n");
        return 0;
    }
    printf("ID | Title | Subject | Uploader | StoredFile\n");
    printf("-------------------------------------------------------------\n");
    char line[1024];
    while (fgets(line, sizeof(line), db)) {
        int id;
        char title[256], subject[256], uploader[256], stored[512];
        if (sscanf(line, "%d|%255[^|]|%255[^|]|%255[^|]|%511[^\n]\n", &id, title, subject, uploader, stored) >= 4) {
            printf("%d | %s | %s | %s | %s\n", id, title, subject, uploader, stored);
        }
    }
    fclose(db);
    return 0;
}

int cmd_search(const char *query) {
    FILE *db = fopen(DB_FILE, "r");
    if (!db) {
        printf("No notes found.\n");
        return 0;
    }
    char qlow[256];
    safe_str(query, qlow, sizeof(qlow));
    for (int i=0; qlow[i]; ++i) if (qlow[i]>='A' && qlow[i]<='Z') qlow[i]+=32;
    char line[1024];
    int found = 0;
    printf("Search results for \"%s\":\n", query);
    printf("ID | Title | Subject | Uploader | StoredFile\n");
    printf("-------------------------------------------------------------\n");
    while (fgets(line, sizeof(line), db)) {
        int id;
        char title[256], subject[256], uploader[256], stored[512];
        if (sscanf(line, "%d|%255[^|]|%255[^|]|%255[^|]|%511[^\n]\n", &id, title, subject, uploader, stored) >= 4) {
            char tmp[800];
            snprintf(tmp, sizeof(tmp), "%s %s %s", title, subject, uploader);
            // lowercase
            for (int i=0; tmp[i]; ++i) if (tmp[i]>='A' && tmp[i]<='Z') tmp[i]+=32;
            if (strstr(tmp, qlow)) {
                printf("%d | %s | %s | %s | %s\n", id, title, subject, uploader, stored);
                found = 1;
            }
        }
    }
    if (!found) printf("No matches.\n");
    fclose(db);
    return 0;
}

int cmd_download(int id, const char *dest_path) {
    FILE *db = fopen(DB_FILE, "r");
    if (!db) {
        fprintf(stderr, "No DB found.\n");
        return 1;
    }
    int found = 0;
    char line[1024];
    char stored[512];
    while (fgets(line, sizeof(line), db)) {
        int rid;
        char title[256], subject[256], uploader[256];
        if (sscanf(line, "%d|%255[^|]|%255[^|]|%255[^|]|%511[^\n]\n", &rid, title, subject, uploader, stored) >= 5) {
            if (rid == id) { found = 1; break; }
        }
    }
    fclose(db);
    if (!found) {
        fprintf(stderr, "ID %d not found.\n", id);
        return 2;
    }
    // copy stored -> dest_path (dest_path may be directory or file)
    struct stat st;
    int isdir = 0;
    if (stat(dest_path, &st) == 0 && (st.st_mode & S_IFDIR)) isdir = 1;

    char out[TMPBUF];
    if (isdir) {
        // get basename of stored
        const char *b = strrchr(stored, '/');
#ifdef _WIN32
        if (!b) b = strrchr(stored, '\\');
#endif
        if (!b) b = stored; else b++;
        snprintf(out, sizeof(out), "%s/%s", dest_path, b);
    } else {
        snprintf(out, sizeof(out), "%s", dest_path);
    }

    if (copy_file(stored, out) != 0) {
        fprintf(stderr, "Failed to copy file to destination.\n");
        return 3;
    }
    printf("Downloaded to %s\n", out);
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        printf("Usage:\n");
        printf("  %s add <title> <subject> <uploader> <src_file>\n", argv[0]);
        printf("  %s list\n", argv[0]);
        printf("  %s search <query>\n", argv[0]);
        printf("  %s download <id> <dest_path>\n", argv[0]);
        return 0;
    }
    if (strcmp(argv[1], "add")==0) {
        if (argc < 6) { fprintf(stderr, "add requires 4 args\n"); return 1; }
        return cmd_add(argv[2], argv[3], argv[4], argv[5]);
    } else if (strcmp(argv[1], "list")==0) {
        return cmd_list();
    } else if (strcmp(argv[1], "search")==0) {
        if (argc < 3) { fprintf(stderr,"search requires query\n"); return 1; }
        return cmd_search(argv[2]);
    } else if (strcmp(argv[1], "download")==0) {
        if (argc < 4) { fprintf(stderr,"download requires id and dest\n"); return 1; }
        int id = atoi(argv[2]);
        return cmd_download(id, argv[3]);
    } else {
        fprintf(stderr, "Unknown command.\n");
        return 1;
    }
}
