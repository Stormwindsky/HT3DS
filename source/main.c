/*
 * HT3DS - Graphical HTML Viewer with CSS/JS Stubs & File Browser
 * 
 * MIT No Attribution (MIT-0)
 * 
 * Permission is hereby granted, free of charge, to any person obtaining a copy of this
 * software and associated documentation files (the "Software"), to deal in the Software
 * without restriction, including without limitation the rights to use, copy, modify,
 * merge, publish, distribute, sublicense, and/or sell copies of the Software, and to
 * permit persons to whom the Software is furnished to do so.
 * 
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A
 * PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT
 * HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION
 * OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE
 * SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */

#include <3ds.h>
#include <citro2d.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <ctype.h>
#include <stdbool.h>

#define BASE_DIR "sdmc:/3ds/HT3DS"
#define MAX_FILES 64
#define MAX_FILENAME_LEN 256
#define MAX_HTML_SIZE 16384

#define SCREEN_WIDTH  400
#define SCREEN_HEIGHT 240
#define MARGIN_X      12
#define LINE_HEIGHT   16

// Colors (RGBA)
#define COLOR_BG          C2D_Color32(255, 255, 255, 255) // White background
#define COLOR_DEFAULT_TEXT C2D_Color32(20, 20, 20, 255)   // Dark gray body text
#define COLOR_HEADER      C2D_Color32(20, 20, 120, 255)   // Dark Blue headers
#define COLOR_HR          C2D_Color32(180, 180, 180, 255) // Light gray divider line
#define COLOR_IMG_BOX     C2D_Color32(220, 220, 220, 255) // Local image container frame
#define COLOR_BAR_BG      C2D_Color32(230, 230, 230, 255) // Top header bar
#define COLOR_BAR_TEXT    C2D_Color32(50, 50, 50, 255)    // Header bar text

typedef enum {
    STATE_MENU,
    STATE_VIEWER
} AppState;

AppState current_state = STATE_MENU;

char file_list[MAX_FILES][MAX_FILENAME_LEN];
int file_count = 0;
int selected_file_idx = 0;
char current_file_path[512];

char html_buffer[MAX_HTML_SIZE];
float scroll_y = 30.0f;
float total_content_height = 0.0f;

PrintConsole bottomConsole;

// Scan sdmc:/3ds/HT3DS/ directory for HTML files
void scan_html_files(void) {
    file_count = 0;
    DIR *dir = opendir(BASE_DIR);
    if (!dir) return;

    struct dirent *ent;
    while ((ent = readdir(dir)) != NULL && file_count < MAX_FILES) {
        if (ent->d_type == DT_REG || ent->d_type == DT_UNKNOWN) {
            char *ext = strrchr(ent->d_name, '.');
            if (ext && (strcasecmp(ext, ".html") == 0 || strcasecmp(ext, ".htm") == 0)) {
                snprintf(file_list[file_count], sizeof(file_list[file_count]), "%s", ent->d_name);
                file_count++;
            }
        }
    }
    closedir(dir);
}

void load_html_file(const char *filepath) {
    FILE *file = fopen(filepath, "r");
    if (file == NULL) {
        snprintf(html_buffer, sizeof(html_buffer), "%s", "<html><body><h1>Error</h1><p>Failed to load file.</p></body></html>");
        return;
    }

    size_t bytesRead = fread(html_buffer, 1, MAX_HTML_SIZE - 1, file);
    html_buffer[bytesRead] = '\0';
    fclose(file);
    scroll_y = 30.0f;
}

bool match_tag(const char *tag, const char *target) {
    return strcasecmp(tag, target) == 0;
}

// Basic CSS color parser: supports hex (#RRGGBB) and simple names
u32 parse_css_color(const char *attr) {
    const char *color_str = strstr(attr, "color:");
    if (!color_str) return COLOR_DEFAULT_TEXT;
    
    color_str += 6;
    while (*color_str == ' ') color_str++;

    if (*color_str == '#') {
        unsigned int r = 0, g = 0, b = 0;
        if (sscanf(color_str, "#%02x%02x%02x", &r, &g, &b) == 3) {
            return C2D_Color32(r, g, b, 255);
        }
    } else if (strncasecmp(color_str, "red", 3) == 0) {
        return C2D_Color32(220, 20, 20, 255);
    } else if (strncasecmp(color_str, "green", 5) == 0) {
        return C2D_Color32(20, 160, 20, 255);
    } else if (strncasecmp(color_str, "blue", 4) == 0) {
        return C2D_Color32(20, 20, 220, 255);
    } else if (strncasecmp(color_str, "gray", 4) == 0) {
        return C2D_Color32(128, 128, 128, 255);
    }

    return COLOR_DEFAULT_TEXT;
}

// Render HTML layout onto Top Screen canvas
void render_html_content(C2D_TextBuf text_buf) {
    float cur_x = MARGIN_X;
    float cur_y = scroll_y;

    u32 current_text_color = COLOR_DEFAULT_TEXT;
    int header_level = 0;

    char tag_buf[256];
    int tag_idx = 0;
    bool in_tag = false;

    char word_buf[256];
    int word_idx = 0;

    C2D_TextBufClear(text_buf);

    for (size_t i = 0; html_buffer[i] != '\0'; i++) {
        char c = html_buffer[i];

        if (c == '<') {
            in_tag = true;
            tag_idx = 0;
            tag_buf[0] = '\0';
            continue;
        }

        if (c == '>') {
            in_tag = false;
            tag_buf[tag_idx] = '\0';

            // Handle inline CSS style
            if (strstr(tag_buf, "style=")) {
                current_text_color = parse_css_color(tag_buf);
            }

            // Inline JavaScript parser stub
            if (match_tag(tag_buf, "script") || strncasecmp(tag_buf, "script", 6) == 0) {
                while (html_buffer[i] != '\0') {
                    if (html_buffer[i] == '<' && strncasecmp(&html_buffer[i], "</script>", 9) == 0) {
                        i += 8;
                        break;
                    }
                    i++;
                }
                continue;
            }

            // Local Image rendering frame (GIF explicitly ignored)
            if (strncasecmp(tag_buf, "img", 3) == 0) {
                if (strstr(tag_buf, ".gif") == NULL) { // Block GIF files
                    cur_y += 6.0f;
                    if (cur_y > 15.0f && cur_y < SCREEN_HEIGHT) {
                        C2D_DrawRectangle(cur_x, cur_y, 0.5f, 120.0f, 60.0f, COLOR_IMG_BOX, COLOR_IMG_BOX, COLOR_IMG_BOX, COLOR_IMG_BOX);
                        C2D_Text img_label;
                        C2D_TextParse(&img_label, text_buf, "[Local Image]");
                        C2D_TextOptimize(&img_label);
                        C2D_DrawText(&img_label, C2D_WithColor, cur_x + 10.0f, cur_y + 22.0f, 0.6f, 0.45f, 0.45f, COLOR_BAR_TEXT);
                    }
                    cur_y += 68.0f;
                    cur_x = MARGIN_X;
                }
                continue;
            }

            // Standard Tag Parsing
            if (match_tag(tag_buf, "h1")) {
                cur_y += 10.0f; cur_x = MARGIN_X; header_level = 1;
            } else if (match_tag(tag_buf, "/h1")) {
                cur_y += LINE_HEIGHT * 1.5f; cur_x = MARGIN_X; header_level = 0; current_text_color = COLOR_DEFAULT_TEXT;
            } else if (match_tag(tag_buf, "h2")) {
                cur_y += 8.0f; cur_x = MARGIN_X; header_level = 2;
            } else if (match_tag(tag_buf, "/h2")) {
                cur_y += LINE_HEIGHT * 1.3f; cur_x = MARGIN_X; header_level = 0; current_text_color = COLOR_DEFAULT_TEXT;
            } else if (match_tag(tag_buf, "p") || match_tag(tag_buf, "/p")) {
                cur_y += LINE_HEIGHT * 1.2f; cur_x = MARGIN_X; current_text_color = COLOR_DEFAULT_TEXT;
            } else if (match_tag(tag_buf, "br") || match_tag(tag_buf, "br/")) {
                cur_y += LINE_HEIGHT; cur_x = MARGIN_X;
            } else if (match_tag(tag_buf, "li")) {
                cur_y += LINE_HEIGHT; cur_x = MARGIN_X + 15.0f;
                if (cur_y > 20.0f && cur_y < SCREEN_HEIGHT) {
                    C2D_DrawCircleSolid(cur_x - 8.0f, cur_y + 6.0f, 0.5f, 3.0f, COLOR_DEFAULT_TEXT);
                }
            } else if (match_tag(tag_buf, "/li")) {
                cur_x = MARGIN_X;
            } else if (match_tag(tag_buf, "hr") || match_tag(tag_buf, "hr/")) {
                cur_y += 8.0f;
                if (cur_y > 20.0f && cur_y < SCREEN_HEIGHT) {
                    C2D_DrawRectangle(MARGIN_X, cur_y, 0.5f, SCREEN_WIDTH - (MARGIN_X * 2), 2.0f, COLOR_HR, COLOR_HR, COLOR_HR, COLOR_HR);
                }
                cur_y += 12.0f; cur_x = MARGIN_X;
            }
            continue;
        }

        if (in_tag) {
            if (tag_idx < (int)sizeof(tag_buf) - 1) {
                tag_buf[tag_idx++] = c;
            }
            continue;
        }

        // Process words
        if (isspace((unsigned char)c) || c == '\n' || c == '\r') {
            if (word_idx > 0) {
                word_buf[word_idx] = '\0';

                float text_scale = 0.5f;
                u32 text_color = (header_level > 0) ? COLOR_HEADER : current_text_color;

                if (header_level == 1) text_scale = 0.8f;
                if (header_level == 2) text_scale = 0.65f;

                C2D_Text text_obj;
                C2D_TextParse(&text_obj, text_buf, word_buf);
                C2D_TextOptimize(&text_obj);

                float width, height;
                C2D_TextGetDimensions(&text_obj, text_scale, text_scale, &width, &height);

                if (cur_x + width > (SCREEN_WIDTH - MARGIN_X)) {
                    cur_x = (match_tag(tag_buf, "li") ? MARGIN_X + 15.0f : MARGIN_X);
                    cur_y += LINE_HEIGHT * (header_level > 0 ? 1.4f : 1.0f);
                }

                if (cur_y >= 15.0f && cur_y <= SCREEN_HEIGHT) {
                    C2D_DrawText(&text_obj, C2D_WithColor, cur_x, cur_y, 0.5f, text_scale, text_scale, text_color);
                }

                cur_x += width + (6.0f * text_scale);
                word_idx = 0;
            }
        } else {
            if (word_idx < (int)sizeof(word_buf) - 1) {
                word_buf[word_idx++] = c;
            }
        }
    }

    total_content_height = (cur_y - scroll_y) + 40.0f;
}

// Render bottom terminal interface and touchscreen buttons
void render_bottom_terminal_ui(void) {
    consoleSelect(&bottomConsole);
    printf("\x1b[1;1H"); // Move cursor to top-left
    printf("==================================\n");
    printf("   HT3DS FILE SELECTOR & CONTROLS \n");
    printf("==================================\n\n");

    if (current_state == STATE_MENU) {
        printf("Available HTML files in /3ds/HT3DS/:\n\n");
        if (file_count == 0) {
            printf("  [No HTML files found!]\n");
            printf("  Please place .html files in SD card:\n");
            printf("  /3ds/HT3DS/\n");
        } else {
            for (int i = 0; i < file_count; i++) {
                if (i == selected_file_idx) {
                    printf(" -> > %s <\n", file_list[i]);
                } else {
                    printf("    %s\n", file_list[i]);
                }
            }
        }
        printf("\n\n----------------------------------\n");
        printf(" Controls: [D-Pad] Select | [A] Open\n");
        printf(" Touch Screen Buttons:\n");
        printf(" [ TOUCH HERE TO OPEN SELECTED FILE ]\n");
    } else {
        printf(" Currently Viewing:\n %s\n\n", current_file_path);
        printf("----------------------------------\n");
        printf(" Controls:\n");
        printf("  D-Pad Up/Down : Scroll HTML\n");
        printf("  Button X      : Reload File\n");
        printf("  Button B      : Back to Menu\n");
        printf("----------------------------------\n\n");
        printf(" Touch Screen Navigation:\n");
        printf("  +------------------------------+\n");
        printf("  |   [ BACK TO FILE MENU ]      |\n");
        printf("  +------------------------------+\n");
        printf("  |   [ RELOAD FILE ]            |\n");
        printf("  +------------------------------+\n");
    }
}

int main(int argc, char **argv) {
    gfxInitDefault();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();

    C3D_RenderTarget *top = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    consoleInit(GFX_BOTTOM, &bottomConsole);

    C2D_TextBuf text_buf = C2D_TextBufNew(4096);

    Result rc = romfsInit();
    scan_html_files();

    while (aptMainLoop()) {
        hidScanInput();
        u32 kDown = hidKeysDown();
        u32 kHeld = hidKeysHeld();
        touchPosition touch;
        hidTouchRead(&touch);

        if (kDown & KEY_START) break; // Exit homebrew

        if (current_state == STATE_MENU) {
            if ((kDown & KEY_UP) && selected_file_idx > 0) selected_file_idx--;
            if ((kDown & KEY_DOWN) && selected_file_idx < file_count - 1) selected_file_idx++;

            // Open selected file via A key or Touch Screen
            if ((kDown & KEY_A) || (kDown & KEY_TOUCH)) {
                if (file_count > 0) {
                    snprintf(current_file_path, sizeof(current_file_path), "%s/%s", BASE_DIR, file_list[selected_file_idx]);
                    load_html_file(current_file_path);
                    current_state = STATE_VIEWER;
                }
            }
        } else if (current_state == STATE_VIEWER) {
            // Scroll logic
            if (kHeld & KEY_DUP || kHeld & KEY_CPAD_UP) {
                scroll_y += 4.0f;
                if (scroll_y > 30.0f) scroll_y = 30.0f;
            }
            if (kHeld & KEY_DDOWN || kHeld & KEY_CPAD_DOWN) {
                scroll_y -= 4.0f;
                if (scroll_y < -(total_content_height - SCREEN_HEIGHT)) {
                    scroll_y = -(total_content_height - SCREEN_HEIGHT);
                }
            }

            // Key Controls
            if (kDown & KEY_X) {
                load_html_file(current_file_path); // Reload current file
            }
            if (kDown & KEY_B) {
                scan_html_files();
                current_state = STATE_MENU; // Back button to menu
            }

            // Touch Screen Controls
            if (kDown & KEY_TOUCH) {
                // Touch Back Button zone
                if (touch.py >= 140 && touch.py <= 180) {
                    scan_html_files();
                    current_state = STATE_MENU;
                }
                // Touch Reload Button zone
                else if (touch.py >= 185 && touch.py <= 220) {
                    load_html_file(current_file_path);
                }
            }
        }

        // Render Frame on Top Screen
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TargetClear(top, COLOR_BG);
        C2D_SceneBegin(top);

        if (current_state == STATE_VIEWER) {
            render_html_content(text_buf);

            // Top Status Bar
            C2D_DrawRectangle(0, 0, 0.9f, SCREEN_WIDTH, 22.0f, COLOR_BAR_BG, COLOR_BAR_BG, COLOR_BAR_BG, COLOR_BAR_BG);
            C2D_Text status_text;
            C2D_TextParse(&status_text, text_buf, "HT3DS Viewer | [B] Back | [X] Reload");
            C2D_TextOptimize(&status_text);
            C2D_DrawText(&status_text, C2D_WithColor, 8.0f, 4.0f, 1.0f, 0.45f, 0.45f, COLOR_BAR_TEXT);
        } else {
            // Display empty background menu screen on top target
            C2D_Text menu_title;
            C2D_TextParse(&menu_title, text_buf, "HT3DS File Browser\n\nPlease select a file on the bottom screen.");
            C2D_TextOptimize(&menu_title);
            C2D_DrawText(&menu_title, C2D_WithColor, 20.0f, 80.0f, 0.5f, 0.6f, 0.6f, COLOR_HEADER);
        }

        C3D_FrameEnd(0);

        // Render Bottom Screen Terminal & Touch Controls
        render_bottom_terminal_ui();
    }

    C2D_TextBufDelete(text_buf);
    C2D_Fini();
    C3D_Fini();
    if (R_SUCCEEDED(rc)) romfsExit();
    gfxExit();
    return 0;
}
