#include "ANSIescape.h" 
#define BORDERSYM "&"
#ifdef DEBUG
  const int DB = 1;
#else
  const int DB = 0;
#endif

#define LOG(fmt, ...)  fprintf(stderr, "[LOG] " fmt "\n", ##__VA_ARGS__)

typedef struct {
    struct winsize win;
    const int gwidth, gheight; // width and height of the game field
    const int xpercent, ypercent; //positioning of the gameboard
    int winwidth, winheight;
    int gpx, gpy, lpx, lpy, rpy, rpx; // global coordinates (gpx, gpy) and game coordinates (x, y)
    int ghx, ghy, gmx, gmy, ghx1, ghx2; // home coords and max coords
    int runcond, opcond;
    bool insertmode, endclear;
    unsigned char left, right, and, or, xor;
    unsigned char lbuf[33], rbuf[33], abuf[33], sbuf[33];
    char *openfield; // pointer to the open field array
    char *colorfield;
    // char *fgcolorfield;
    // char *bgcolorfield;
} field;

void outfield(field *face, const char *filename);
// struct winsize getwin();
void ss_openfield(field *face, int x, int y, char value);
void ss_colorfield(field *face, int x, int y, char value);
void simple_set_1d(field *face, int xypos, char value);
char simple_get(field *face, int x, int y);
char sg_openfield(field *face, int x, int y);
void renderfield(field *face);
void player(field *face);
int gameloop(field *face);
field setfield(int gwidth, int gheight);
void indexify(field *face);
void datacols(field *face, int width);
void scrape(field *face,  int x, int y, unsigned char *value);
// void scrape(field *face,  int x, int y, char *buf, unsigned char value);
// void scrape(field *face,  int x, int y, unsigned char *value);
void charcopy(field *face,  int x, int y, char *buf, unsigned char value);
void colorize(char colors);



void outfield(field *face, const char *filename) {
    FILE *file = fopen(filename, "w");
    if (file == NULL) {
        printf("Error: Could not open file %s\n", filename);
        return;
    }
    for (int i = 0; i < face->gheight; i++) {
        for (int j = 0; j < face->gwidth; j++) {
            fprintf(file, "%c", sg_openfield(face, j, i));
            if (j < face->gwidth - 1) {
                fprintf(file, "");
            }
        }
        fprintf(file, "\n");
    }
    fclose(file);
}

void ss_openfield(field *face, int x, int y, char value) {
    if (x >= 0 && x < face->gwidth && y >= 0 && y < face->gheight) {
        face->openfield[y * face->gwidth + x] = value;
    }
}

void ss_colorfield(field *face, int x, int y, char value) {
    if (x >= 0 && x < face->gwidth && y >= 0 && y < face->gheight) {
        face->colorfield[y * face->gwidth + x] = value;
    }
}

void simple_set_1d(field *face, int xypos, char value) {
    face->openfield[xypos] = value;
}

char sg_openfield(field *face, int gx, int gy) {
    if (gx >= 0 && gx < face->gwidth && gy >= 0 && gy < face->gheight) {
        return face->openfield[gy * face->gwidth + gx];
    }
    return '\0'; // Return null character if out of bounds
}

char simple_get_1d(field *face, int xypos) {
    if (xypos >= 0 && xypos < face->gwidth * face->gheight) {
        return face->openfield[xypos];
    }
    // return face->openfield[xypos];
    return '\0'; // Return null character if out of bounds
}

void winpos(field *face) {
  struct winsize w = getwin();
  if (w.ws_col != face->winwidth || w.ws_row != face->winheight) {
    clearterm();
    face->win = w;
    face->winwidth = w.ws_col;
    face->winheight = w.ws_row;
    face->ghx = (face->win.ws_col / (100/ face->xpercent)) - (face->gwidth / 2),
    face->ghy = (face->win.ws_row / (100/ face->ypercent)) - (face->gheight / 2),
    // .gpx = (face.win.ws_col / (100/ face.xpercent)) - (face.gwidth / 2),
    // .gpy = (face.win.ws_row / (100/ face.ypercent)) - (face.gheight / 2),
    // face->ghx = (w.ws_col / 2) - (face->gwidth / 2);
    // face->gpx = (w.ws_col / 2) - (face->gwidth / 2);
    // face->ghy = (w.ws_row / 4) - (face->gheight / 2);
    // face->gpy = (w.ws_row / 2) - (face->gheight / 2);
    face->ghx1 = face->ghx + 14;
    face->ghx2 = face->ghx + 26;        
    face->gmx = 24 + face->ghx;
    face->gmy = face->ghy + (face->gheight - 1);
    face->gpx = face->ghx + face->lpx;
    face->gpy = face->ghy + face->lpy;
  }
}

void renderfield(field *face) {
  winpos(face);
  clearcolor();
  fgcolor(BLUE);
  bgcolor(BLUE);
  cpos(face->ghx - 1, face->ghy - 2);
  for (int i = 0; i <= face->gwidth + 1; i++) {
    printf(BORDERSYM);
  }
  cpos(face->ghx - 1, face->ghy - 1);
  for (int i = 0; i <= face->gwidth + 1; i++) {
    printf(BORDERSYM);
  }
  for (int y = face->ghy; y < face->ghy + face->gheight; y++) {
    cpos(face->ghx - 1, y);
    printf(BORDERSYM);
    for (int x = 1; x <= face->gwidth; x++) {
      printf(" ");
    }
    printf(BORDERSYM);
  }
  cpos(face->ghx - 1, face->ghy + face->gheight);
  for (int i = 0; i <= face->gwidth + 1; i++) {
    printf(BORDERSYM);
  }
  clearcolor();
  fgcolor(WHITE);
  bgcolor(BLUE);
  cpos(face->ghx, face->ghy);
  printf("0b%b", face->left);
  cpos(face->ghx, face->ghy - 2);
  printf("pxy: %d %d gpxy: %d %d rpxy: %d %d ", face->gpx, face->gpy, face->lpx, face->lpy, ( face->gpx - face->rpx ), (face->gpy - face->rpy ) );
  #ifdef DEBUG   
  cpos(5, face->ghy + face->gheight + 2);
  printf("OF char: %c CF char: %c lbuf: %s addr: %p", sg_openfield(face, face->lpx, face->lpy), face->colorfield[face->lpy * face->gwidth + face->lpx], face->lbuf, &face->openfield[face->lpy * face->gwidth + face->lpx]);
  cpos(5, face->ghy + face->gheight + 3);
  printf("opcond: %d and: %02X or: %02X xor: %02X", face->opcond, face->and, face->or, face->xor);
  #endif
  // printf("Aint no way: %8s ", face->sbuf);
  for (int row = 0; row < face->gheight; row++) {
    cpos(face->ghx, face->ghy + row);
    for (int col = 0; col < face->gwidth; col++) {
      char cell = face->openfield[row * face->gwidth + col];
      if (cell == ' ') {
        bgcolor(LIGHTCYAN);
        printf(" ");
      } else if (cell == '0') {
        bgcolor(YELLOW);
        fgcolor(RED);
        printf("%c", cell);
      } else if (cell == '1') {
        bgcolor(YELLOW);
        fgcolor(BLUE);
        printf("%c", cell);
      } else if (cell == '_') {
        // printf("\033[48;2;%d;%d;%dm",red,green,blue);
        // bgcolor(0x0000AA);
        bgcolor(BLUE);
        fgcolor(BLUE);
        printf("%c", cell);
      } else {
        bgcolor(YELLOW);
        fgcolor(BLACK);
        printf("%c", cell);
      }
      switch (face->colorfield[row * face->gwidth + col]) {
        case 0:
          // default color
          break;
        case 1:
          // example: set foreground to red
          fgcolor(RED);
          break;
        case 2:
          // example: set background to green
          bgcolor(GREEN);
          break;
        // Add more cases for different color codes as needed
      }
    }
  }
  fgcolor(BLACK);
  bgcolor(YELLOW);


  cpos(face->ghx + 8, face->ghy - 1);
  switch (face->opcond) {
    case 1:
      // cpos(face->ghx + 8, face->ghy - 1);
      printf("AND MODE");
      // ss_openfield(face, 12, 1, '&');
    break;
    case 2:
      printf("OR MODE");
      // ss_openfield(face, 12, 1, '|')  ;
    break;
    case 3:
      printf("XOR MODE");
      // ss_openfield(face, 12, 1, '^');
    break;
    case 4:
      printf("NOT MODE");
      // ss_openfield(face, 12, 1, '~');
    break;
    case 5:
      printf("LEFT SHIFT MODE");
      // ss_openfield(face, 12, 1, '<');
    break;
    case 6:
      printf("RIGHT SHIFT MODE");
      // ss_openfield(face, 12, 1, '>');
    break;
    default:
      printf("NO OP MODE");
    break;
  }
  // } else {
  //   bgcolor(BLACK);
  //   cpos(face->ghx-2, face->ghy + face->gheight + 2);
  //   printf("NORMAL MODE");
}

// Helper function to read escape sequences (arrow keys, etc.)
char read_escape_sequence(void) {
    char seq[3];
    if (getchar() == '[') {  // ESC [
        char arrow = getchar();
        switch (arrow) {
            case 'A': return 'k';  // Up -> k
            case 'B': return 'j';  // Down -> j
            case 'C': return 'l';  // Right -> l
            case 'D': return 'h';  // Left -> h
            default:  return '\0';
        }
    }
    return '\0';
}

// Helper function to move cursor with bounds checking
void move_cursor(field *face, int dx, int dy) {
    int new_px = face->gpx + dx;
    int new_py = face->gpy + dy;
    #ifdef DEBUG 
    face->gpx = new_px;
    face->gpy = new_py;
    #else 
    if (new_px >= face->ghx && new_px <= face->gmx)
        face->gpx = new_px;
    if (new_py >= face->ghy && new_py <= face->gmy)
        face->gpy = new_py;
    #endif  
}

void player(field *face) {
    indexify(face);
    int ch;
    
    ch = getchar();
    
    // Handle escape sequences (arrow keys)
    if (ch == 27) {
        int arrow = read_escape_sequence();
        if (arrow != '\0') {
            ch = arrow;
        } else {
            return;
        }
    }
    
    // if (!face->insertmode) {
        // Normal mode (navigation and commands)
        switch (ch) {
            // Movement
            case 'h':
                move_cursor(face, -1, 0);
                break;
            case 'j':
                move_cursor(face, 0, 1);
                break;
            case 'k':
                move_cursor(face, 0, -1);
                break;
            case 'l':
                move_cursor(face, 1, 0);
                break;
            
            // Line navigation
            // case '0':
            //     face->gpx = face->ghx;
            //     break;
            case '$':
                face->gpx = face->ghx + (face->gwidth - 1);
                break;
            
            // Commands
            // case 'i':
            //     face->insertmode = true;
            //     break;
            case 'q':
                face->runcond = 0;
                break;
            case 'm':
                face->rpx = face->gpx;
                face->rpy = face->gpy;
                break;
            case '`':
                // Toggle current cell between '0' and '1'
                ch = sg_openfield(face, face->lpx, face->lpy);
                ss_openfield(face, face->lpx, face->lpy, (ch == '1') ? '0' : '1');
                break;
            case '0':
            case '1':
            case '2':
            case '3':
            case '4':
            case '5':
            case '6':
            case '7':
            case '8':
            case '9':
            case 'a':
            case 'b':
            case 'c':
            case 'd':
            case 'e':
            case 'f':
                // Write hex/operator char to current cell and advance cursor
                ss_openfield(face, face->lpx, face->lpy, ch);
                if (face->gpx < face->gmx)
                    face->gpx++;
                break;
            case '&':
                face->opcond = 1;
                break;
            case '|':
                face->opcond = 2;
                break;
            case '^':
                face->opcond = 3;
                break;
            case '>':
                face->opcond = 6;
                break;
            case '<':
                face->opcond = 5;
                break;
            case '~':
                face->opcond = 4;
                // ss_openfield(face, 12, 1, ch);
                break;
            // case 'r':
            //     // Reserved for future use
            //     break;
            default:
                break;
        }
    indexify(face);
}
// }


int gameloop(field *face) {
    enable_raw_mode();   // switch terminal into raw mode so input/output behave character-by-character
    while (face->runcond == 1) {
      // player(face); 
      // char centstat= sg_openfield(face, 12, 1);
      fgcolor(BLACK);
      bgcolor(YELLOW);
      // cpos(60, face->ghy + face->gheight + 0);
      // cpos(face->ghx1, face->ghy + face->gheight + 0);
      // 
      
    switch (face->opcond) {
      case 1:
        // cpos(face->ghx + 8, face->ghy - 1);
        // printf("AND MODE");
        ss_openfield(face, 12, 1, '&');
        face->and = face->left & face->right;
      break;
      case 2:
        ss_openfield(face, 12, 1, '|')  ;
        face->and = face->left | face->right;
      break;
      case 3:
        ss_openfield(face, 12, 1, '^');
        face->and = face->left ^ face->right;
      break;
      case 4:
        ss_openfield(face, 12, 1, '~');
        face->and = ~face->left;
      break;
      case 5:
        ss_openfield(face, 12, 1, '<');
        face->and = face->left << face->right;
      break;
      case 6:
        ss_openfield(face, 12, 1, '>');
        face->and = face->left >> face->right;
      break;
      default:
      break;
    }

      charcopy(face, (face->ghx2 - face->ghx), 0, face->abuf, face->and);
      
      renderfield(face);
      chome();
      bgcolor(LIGHTCYAN);
      // renderfield(face);
      cpos(face->gpx, face->gpy);
      fgcolor(BLUE);
      bgcolor(WHITE);
      clearcolor();
      player(face);
      scrape(face, (face->ghx1 - face->ghx), 0, &face->right);
      scrape(face, 0, 0, &face->left);
      charcopy( face, (face->ghx1 - face->ghx), 0, face->rbuf, face->right);
      charcopy( face, 0, 0, face->lbuf, face->left);
      renderfield(face);
      // if (face->opcond != 0) {
      // renderfield(face);
      // }
    }
    clearcolor();       // reset terminal colors back to defaults
    disable_raw_mode();  // restore terminal settings before exiting
    chome();            // move the cursor to the top-left corner
    free(face->openfield); // free the dynamically allocated openfield array
    free(face->colorfield); // free the dynamically allocated colorfield array
    return face->runcond;
}


field setfield(int gwidth, int gheight) {
    // &face->w = getwin();
    // w
    // struct winsize w = getwin();;
    // ioctl(STDOUT_FILENO, TIOCGWINSZ, &face->w);

    field face = {
        .win = getwin(),
        .gwidth = gwidth,
        .gheight = gheight,
        .xpercent = 50,
        .ypercent = 50,
         //if gameboard is centered 
        // .ghx = (face.win.ws_col / (100/ face.xpercent)) - (face.gwidth / 2),
        // .ghy = (face.win.ws_row / (100/ face.ypercent)) - (face.gheight / 2),
        // .gpx = (face.win.ws_col / (100/ face.xpercent)) - (face.gwidth / 2),
        // .gpy = (face.win.ws_row / (100/ face.ypercent)) - (face.gheight / 2),
        // .gpx = face.ghx,
        // .gpy = face.ghy,
        // .ghx1 = face.ghx + 14,
        // .ghx2 = face.ghx + 26,        
        // .gmx = face.ghx + (face.gwidth - 1), //May be reassigned in middlecol()
        // .gmx = 24 + face.ghx,
        // .gmy = face.ghy + (face.gheight - 1),
        .lpx = 0,
        .lpy = 0,
        // .winwidth = face.win.ws_col,
        // .winheight = face.win.ws_row,
        .runcond = 1,
        .opcond = 0,
        .left = '\x04',
        // .lbuf[33] = 
        .right = '\xAF',
        /*
        1: running
        0: stopped by user
        2: ??:?
        */

    };
    winpos(&face);
    fgcolor(BLACK);
    bgcolor(YELLOW);
    #ifdef DEBUG
    printf("gwidth: %d gheight: %d ghx: %d ghy: %d gmx: %d gmy: %d gpx: %d gpy: %d lpx: %d lpy: %d\n", face.gwidth, face.gheight, face.ghx, face.ghy, face.gmx, face.gmy, face.gpx, face.gpy, face.lpx, face.lpy);
    printf("\nBuffer content: lbuf: %s rbuf: %s abuf: %s\n", face.lbuf, face.rbuf, face.abuf);
    #endif
    face.openfield = malloc(sizeof(char) * gwidth * gheight); 
    face.colorfield = malloc(sizeof(char) * gwidth * gheight); 
    // face.fgcolorfield = malloc(sizeof(int) * gwidth * gheight); 
    // face.bgcolorfield = malloc(sizeof(int) * gwidth * gheight); 
    memset(face.colorfield, 0x00, gwidth * gheight);
    memset(face.openfield, ' ', gwidth * gheight);
    return face;
}

void indexify(field *face) {
  face->lpx = face->gpx - face->ghx;
  face->lpy = face->gpy - face->ghy;
}

void datacols(field *face, int width) {
    // int midx = face->gwidth / 2;
    // int maxx =  (face->gwidth - width)/2 - 1;
    int col1 = 11;
    int col2 = 25;
    // face->gmx = col1 + face->ghx - 1;
    // face->gmx = 
    
    for (int y = 0; y < face->gheight; y++) {
      // for (int i = col1; i < col1 + width; i++) {
      // ss_openfield(face, i, y, '_');
      // }
      ss_openfield(face, col1, y, '_');
      ss_openfield(face, col2, y, '_');
      ss_openfield(face, col1 + 1, y, '_');
      ss_openfield(face, col1 + 2, y, '_');
    }
}

void scrape(field *face,  int x, int y, unsigned char *value) {
  // Scrapes data from the field and stores in the left and right buffers
  // *buf = '\0';
  unsigned char bufB[9];
  bufB[9] = '\0';
  unsigned char bufX[3];
  bufX[2] = '\0';
  unsigned char bufD[4];
  bufD[3] = '\0';
  for (int i = 2; i < 10; i++) {
    bufB[i-2] = sg_openfield(face, x + i, y);
  }
  bufX[0] = sg_openfield(face, ( x + 2 ), ( y + 1 )); 
  bufX[1] = sg_openfield(face, ( x + 3 ), ( y + 1 ));
  bufD[0] = sg_openfield(face, ( x + 2 ), ( y + 2 )); 
  bufD[1] = sg_openfield(face, ( x + 3 ), ( y + 2 ));
  bufD[2] = sg_openfield(face, ( x + 4 ), ( y + 2 ));
  unsigned char fromX = strtoul(bufX, NULL, 16);
  unsigned char fromB = strtoul(bufB, NULL, 2);
  unsigned char fromD = strtoul(bufD, NULL, 10);
  #ifdef DEBUG
    printf("scabbed hex: %X\n", fromX);
    printf("scabbed binary: %d\n", fromB);
    printf("scabbed decimal: %d\n", fromD);
  #endif
  switch (face->lpy) {
    case 0:
      *value = fromB;
    break;
    case 1:
      *value = fromX;
    break;
    case 2:
      *value = fromD;
    break;
    default:
      *value = fromX;
    break;
  }

}

void charcopy(field *face,  int x, int y, char *buf, unsigned char value) {
    // snprint formated values to the buffer 
    char bruh[9];
    for (int i = 0; i < 8; i++) {
      bruh[i] = '0' + ((value >> (7 - i)) & 1);
    }
    snprintf(buf, 33, "b#%s X#%02X d#%03d", bruh, (unsigned char)value, (unsigned char)value);
    #ifdef DEBUG
    printf("blused buffer: %s\n", buf);
    #endif
    for (int i = 0; i < 10; i++) {
      ss_openfield(face, x + i, y, buf[i]);
    }
    for (int i = 0; i < 4; i++) {
      ss_openfield(face, x + i, y + 1, buf[11 + i]);
    }
    for (int i = 0; i < 5; i++) {
      ss_openfield(face, x + i, y + 2, buf[16 + i]);
    }
}

int main() {
    #ifdef DEBUG 
    LOG("Starting BitSweeper..%d", 12 );
    #endif
    // struct winsize w = getwin();
    field face = setfield(37, 3);
    datacols(&face, 3);
    gameloop(&face);
    #if DEBUG 
    outfield(&face, "outfield.txt");
    #endif 
    return 0;           // exit the program with success status
}
