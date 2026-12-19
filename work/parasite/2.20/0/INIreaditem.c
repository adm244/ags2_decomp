#include <stdio.h>
#include <string.h>
#include <ctype.h>

// AGS globals and functions
extern struct GameState play;
extern struct GameSetupStruct game;
extern void quit(const char* msg);
extern int INIeof();
extern int INIreadchar(FILE* fin);

// Function to read an INI file item
char* INIreaditem(char* sectn, const char* entry, int errornosect, int offs) {
    FILE* fin;
    char* templine;
    char* tempval;
    int atstart, ch, ii, jj;

    // Open the INI file in binary mode
    fin = fopen("C:\\TC\\CHRISJ.INI", "rb");
    if (fin == NULL) {
        quit("INI_EOF_ERROR");
    }

    // Seek to the specified offset
    fseek(fin, offs, SEEK_SET);

    // Allocate memory for the temporary line and value
    templine = (char*)malloc(180);
    if (templine == NULL) {
        quit("INI_OUT_OF_MEMORY");
    }
    tempval = (char*)malloc(160);
    if (tempval == NULL) {
        free(templine);
        quit("INI_OUT_OF_MEMORY");
    }

    // Convert the section name to uppercase
    strupr(sectn);

    atstart = 1;
    for (;;) {
        // Find the section
        for (;;) {
            ch = INIreadchar(fin);
            if (ch == '[') {
                if (atstart) break;
            } else if ((ch == '\n') | (ch == '\r')) {
                atstart = 1;
            } else {
                atstart = 0;
            }
            if (INIeof()) {
                free(templine);
                free(tempval);
                fclose(fin);
                return NULL;
            }
        }

        // Read the section name
        ii = 0;
        while ((templine[ii] = INIreadchar(fin)) != ']') {
            if (templine[ii] == '\r') {
                quit("INI_INVALID_SECTION");
            }
            ii++;
        }
        templine[ii] = 0;
        strupr(templine);

        // Check if it's the desired section
        if (stricmp(sectn, templine) == 0) break;
    }

    // Read the key-value pairs
    for (ii = 0; ii < 60; ii++) templine[ii] = 0;
    INIreadchar(fin);
    INIreadchar(fin);
    for (;;) {
        ch = INIreadchar(fin);
        if (ch == '\r') {
            INIreadchar(fin);
            continue;
        }
        if (ch == ';') {
            // Skip comments
            while (INIreadchar(fin) != '\n') {
                if (INIeof()) break;
            }
            continue;
        }
        if (INIeof()) {
            free(tempval);
            fclose(fin);
            return NULL;
        }
        ii = 1;
        templine[0] = ch;
        while ((templine[ii] = INIreadchar(fin)) != '=') {
            if (templine[ii] == '\r') {
                quit("INI_NO_VALUE");
            }
            if (INIeof()) {
                free(tempval);
                fclose(fin);
                return NULL;
            }
            ii++;
        }
        templine[ii] = 0;
        for (jj = ii - 1; jj > 0; jj--) {
            if (templine[jj] == ' ') {
                templine[jj] = 0;
            } else {
                break;
            }
        }
        if (stricmp(templine, entry) == 0) {
            // Key found, read the value
            if (INIreadchar(fin) != ' ') {
                fseek(fin, -1, SEEK_CUR);
            }
            ii = 0;
            while ((tempval[ii] = INIreadchar(fin)) != '\r') {
                if (INIeof()) {
                    quit("INI_EOF_ERROR");
                }
                ii++;
            }
            tempval[ii] = 0;
            fclose(fin);
            return tempval;
        }
        while (INIreadchar(fin) != '\r') {
            if (INIeof()) {
                quit("INI_NO_VALUE");
            }
        }
        INIreadchar(fin);
    }

    // Should not reach here
    free(templine);
    free(tempval);
    fclose(fin);
    return NULL;
}
