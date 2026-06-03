#include "ANSIescape.h" 
#define BORDERSYM "&"
#define GWIDTH 37
#define GHEIGHT 3

#ifdef DEBUG
  const int DB = 1;
#else
  const int DB = 0;
#endif

#define LOG(fmt, ...)  fprintf(stderr, "[LOG] " fmt "\n", ##__VA_ARGS__)
  


char **globalfield;
unsigned char globl;
// const unsigned char *globalfield = malloc(sizeof(unsigned char) * 37 * 3); 

typedef struct {
    struct winsize win;
    const int gwidth, gheight; // width and height of the game field
    const int xpercent, ypercent; //positioning of the gameboard
    int winwidth, winheight;
    int gpx, gpy, lpx, lpy, rpy, rpx; // global coordinates (gpx, gpy) and game coordinates (x, y)
    int ghx, ghy, gmx, gmy, ghx1, ghx2; // home coords and max coords
    int runcond, opcond;
    bool insertmode;
    int endclear;
    char bufi;
    int rbufi, lbufi, abufi;
    unsigned char *left, right, and, or, xor;
    unsigned char lbuf[33], rbuf[33], abuf[33], sbuf[33];
    char *openfield; // pointer to the open field array
    unsigned char *colorfield;
    char *comfield;
    // char *fgcolorfield;
    // char *bgcolorfield;
} field;

typedef struct {
  // field pop1, pop2, pop3, pop4;
  field pop[4];
  field sop[4];
  field top[4];
  unsigned char buf[16];
  int gppos[2]; 
  const int oplength[2], buflength;
} regis;

void outfield(field *face, const char *filename);
// struct winsize getwin();
void ss_openfield(field *face, int x, int y, char value);
void ss_colorfield(field *face, int x, int y, char value);
void simple_set_1d(field *face, int xypos, char value);
char simple_get(field *face, int x, int y);
char sg_openfield(field *face, int x, int y);
char sg_colorfield(field *face, int x, int y);
void renderfield(field *face);
void player(field *face, regis *multi);
int gameloop(regis *multi);
// int gameloop(field *face);
field setfield(int gwidth, int gheight, int xpercent, int ypercent);
void indexify(field *face);
void datacols(field *face, int width);
void scrape(field *face,  int x, int y, unsigned char *value);
// void scrape(field *face,  int x, int y, char *buf, unsigned char value);
// void scrape(field *face,  int x, int y, unsigned char *value);
void charcopy(field *face,  int x, int y, char *buf, unsigned char value);
void colorize(char colors);


void colorbyte(bool fgb, bool bgb, unsigned char clr) {
  int fg = (clr >> 4) & 0xF;
  int bg = clr & 0xF;

  if (bgb) { 
    switch (bg) {
      // case 0: bgcolor(BLACK); break;
      case 0: bgcolor(BLACK); break;
      case 1: bgcolor(BLUE); break;
      case 2: bgcolor(GREEN); break;
      case 3: bgcolor(CYAN); break;
      case 4: bgcolor(RED); break;
      case 5: bgcolor(MAGENTA); break;
      case 6: bgcolor(BROWN); break;
      case 7: bgcolor(LIGHTGRAY); break;
      case 8: bgcolor(DARKGRAY); break;
      case 9: bgcolor(LIGHTBLUE); break;
      case 10: bgcolor(LIGHTGREEN); break;
      case 11: bgcolor(LIGHTCYAN); break;
      case 12: bgcolor(LIGHTRED); break;
      case 13: bgcolor(LIGHTMAGENTA); break;
      case 14: bgcolor(YELLOW); break;
      case 15: bgcolor(WHITE); break;
      default: bgcolor(BLACK); break;
    } 
  }
  if (fgb) {  
    switch (fg) {
      case 0: fgcolor(BLACK); break;
      case 1: fgcolor(BLUE); break;
      case 2: fgcolor(GREEN); break;
      case 3: fgcolor(CYAN); break;
      case 4: fgcolor(RED); break;
      case 5: fgcolor(MAGENTA); break;
      case 6: fgcolor(BROWN); break;
      case 7: fgcolor(LIGHTGRAY); break;
      case 8: fgcolor(DARKGRAY); break;
      case 9: fgcolor(LIGHTBLUE); break;
      case 10: fgcolor(LIGHTGREEN); break;
      case 11: fgcolor(LIGHTCYAN); break;
      case 12: fgcolor(LIGHTRED); break;
      case 13: fgcolor(LIGHTMAGENTA); break;
      case 14: fgcolor(YELLOW); break;
      case 15: fgcolor(WHITE); break;
      default: fgcolor(WHITE); break;
    }
  }
}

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
    for (int i = face->gheight; i < 2*face->gheight; i++) {
        for (int j = 0; j < face->gwidth; j++) {
            fprintf(file, "%c", sg_colorfield(face, j, i));
            if (j < face->gwidth - 1) {
                fprintf(file, "%x");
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

char sg_colorfield(field *face, int gx, int gy) {
    if (gx >= 0 && gx < face->gwidth && gy >= 0 && gy < face->gheight) {
        return face->colorfield[gy * face->gwidth + gx];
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
    face->endclear++;
    if (face->endclear > 1) {
      clearterm();
    }
    face->win = w;
    face->winwidth = w.ws_col;
    face->winheight = w.ws_row;
    // face->ghx = (face->win.ws_col / (100 / face->xpercent)) - (face->gwidth / 2),
    // face->ghy = (face->win.ws_row / (100 / face->ypercent)) - (face->gheight / 2),
    face->ghx = (face->win.ws_col * face->xpercent)/100 - (face->gwidth / 2),
    face->ghy = (face->win.ws_row * face->ypercent)/100 - (face->gheight / 2),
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
  // cpos(face->ghx, face->ghy);
  // printf("0b%b", *face->left);
  cpos(face->ghx, face->ghy - 2);
  printf("pxy: %d %d gpxy: %d %d rpxy: %d %d ", face->gpx, face->gpy, face->lpx, face->lpy, ( face->gpx - face->rpx ), (face->gpy - face->rpy ) );
  cpos(face->ghx, face->ghy - 1);
  printf("%X", sg_colorfield(face, face->lpx, face->lpy));
  colorbyte(1, 1, 0x0E);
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
      char ccell = face->colorfield[row * face->gwidth + col];
      if (cell == ' ' && ((ccell & 0x0F) == 0)) {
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
      // } else if (ccell == 1) {
      //     fgcolor(RED);
      //     bgcolor(BLACK);
      //     printf("%c", cell);
      // } else if (ccell == 2) {
      //     bgcolor(GREEN);
      //     fgcolor(BLACK);
      //     printf("%c", cell);
      } else {
        // bgcolor(YELLOW);
        // fgcolor(BLACK);
        colorbyte(0, 1, 0x0E);
        printf("%c", cell);
      }
      // switch (face->colorfield[row * face->gwidth + col]) {
      //   case 0:
      //     // default color
      //     break;
      //   case 1:
      //     // example: set foreground to red
      //     fgcolor(RED);
      //     printf("%c", cell);
      //     break;
      //   case 2:
      //     // example: set background to green
      //     bgcolor(GREEN);
      //     printf("%c", cell);
      //     break;
      //   // Add more cases for different color codes as needed
      // }
    }
  }
  bgcolor(GREEN);
  fgcolor(BLACK);
  cpos(face->gpx,face->gpy);
  ss_colorfield( face, face->gpx, face->gpy, 2);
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

void player(field *face, regis *multi) {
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
            case 'J':
                multi->gppos[1]++;
                break;
            case 'K':
                multi->gppos[1]--;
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
            case 'r':
                ss_colorfield(face, face->lpx, face->lpy, 2);
            //     // Reserved for future use
                break;
            default:
                break;
        }
    indexify(face);
}
// }


int gameloop(regis *multi) {
    bool pong = 0;
    enable_raw_mode();   // switch terminal into raw mode so input/output behave character-by-character
    field *face = &multi->pop[0];
    // field *face;
    while (multi->pop[0].runcond && multi->pop[1].runcond && multi->pop[2].runcond && multi->pop[3].runcond) {
      // player(face);
      for (int j = 0; j < 8; j++) {
      int i = j/2;
      face = &multi->pop[i];
      // player(face); 
      fgcolor(BLACK);
      bgcolor(YELLOW);
      cpos(60, face->ghy + face->gheight + 0);
      cpos(face->ghx1, face->ghy + face->gheight + 0);
      

      
      charcopy( face, (face->ghx1 - face->ghx), 0, face->rbuf, face->right);
      charcopy( face, 0, 0, face->lbuf, *face->left);
    switch (face->opcond) {
      case 1:
        // cpos(face->ghx + 8, face->ghy - 1);
        // printf("AND MODE");
        ss_openfield(face, 12, 1, '&');
        face->and = *face->left & face->right;
      break;
      case 2:
        ss_openfield(face, 12, 1, '|')  ;
        face->and = *face->left | face->right;
      break;
      case 3:
        ss_openfield(face, 12, 1, '^');
        face->and = *face->left ^ face->right;
      break;
      case 4:
        ss_openfield(face, 12, 1, '~');
        face->and = ~*face->left;
      break;
      case 5:
        ss_openfield(face, 12, 1, '<');
        face->and = *face->left << face->right;
      break;
      case 6:
        ss_openfield(face, 12, 1, '>');
        face->and = *face->left >> face->right;
      break;
      case 0:
         face->and = *face->left;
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
      if (i == multi->gppos[1]) {
        player( face, multi);
        scrape(face, (face->ghx1 - face->ghx), 0, &face->right);
        scrape(face, 0, 0, face->left);
      }
      charcopy( face, (face->ghx1 - face->ghx), 0, face->rbuf, face->right);
      charcopy( face, 0, 0, face->lbuf, *face->left);
      renderfield(face);
      // if (face->opcond != 0) {
      // renderfield(face);
      // }
  }
    }
    clearcolor();       // reset terminal colors back to defaults
    disable_raw_mode();  // restore terminal settings before exiting
    chome();            // move the cursor to the top-left corner
    free(face->openfield); // free the dynamically allocated openfield array
    free(face->colorfield); // free the dynamically allocated colorfield array
    return face->runcond;
}


field setfield(const int gwidth, const int gheight, int xpercent, int ypercent) {

    field face = {
        .endclear = 0,
        .win = getwin(),
        .gwidth = gwidth,
        .gheight = gheight,
        .xpercent = xpercent,
        .ypercent = ypercent,
        .lpx = 0,
        .lpy = 0,
        // .winwidth = face.win.ws_col,
        // .winheight = face.win.ws_row,
        .runcond = 1,
        .opcond = 0,
        // .left = '\x04',
        // .left = &buf[0],
        // .lbuf[33] = 
        // .right = '\xAF',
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
    face.comfield = *globalfield;

    // face.comfield = &globalfield;
    face.colorfield = malloc(sizeof(char) * gwidth * gheight); 
    // face.fgcolorfield = malloc(sizeof(int) * gwidth * gheight); 
    // face.bgcolorfield = malloc(sizeof(int) * gwidth * gheight); 
    memset(face.colorfield, 0x00, gwidth * gheight);
    memset(face.openfield, ' ', gwidth * gheight);
    // memset(face.openfield, ' ', gwidth * gheight);
    return face;
}


void freefield(field *face) {
    free(face->openfield);
    free(face->colorfield);
    // free(face->fgcolorfield);
    // free(face->bgcolorfield);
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
    // ss_colorfield(face, x + i,  y, 0x0E);
    colorbyte(1,1,0x0E);
    char bruh[9];
    for (int i = 0; i < 8; i++) {
      bruh[i] = '0' + ((value >> (7 - i)) & 1);
    }
    snprintf(buf, 33, "b#%s X#%02X d#%03d", bruh, (unsigned char)value, (unsigned char)value);
    #ifdef DEBUG
    printf("blused buffer: %s\n", buf);
    #endif
    for (int i = 0; i < 10; i++) {
      ss_colorfield(face, x + i,  y, 0x1E);
      ss_openfield(face, x + i, y, buf[i]);
    }
    for (int i = 0; i < 4; i++) {
      ss_colorfield(face, x + i,  y+1, 0x3E);
      ss_openfield(face, x + i, y + 1, buf[11 + i]);
    }
    for (int i = 0; i < 5; i++) {
      ss_colorfield(face, x + i,  y + 2, 0x1E);
      ss_openfield(face, x + i, y + 2, buf[16 + i]);
    }
}

regis setcomplex() {
  regis multi = {
    .pop[0] = setfield(37, 3, 20, 20),
    .pop[1] = setfield(37, 3, 20, 40),
    .pop[2] = setfield(37, 3, 20, 60),
    .pop[3] = setfield(37, 3, 20, 80),
    .gppos = {0, 0},
    .oplength = {3, 4},
    .buflength = 16
    // .buf[16];
    };

    
    memset(multi.buf, 0x0F, 16 * sizeof(unsigned char));
    for (int i = 0; i < 4; i++) {
    // *multi.pop[i].left = multi.buf[0];
    multi.pop[i].left = &multi.buf[0];
    datacols(&multi.pop[i], 3);
    }
    return multi;
}

int main() {
    
    char *glob = malloc(sizeof(char) * 37 * 3); 
    globalfield = &glob;

    #ifdef DEBUG 
    LOG("Starting BitSweeper..%d", 12 );
    #endif
    // struct winsize w = getwin();
    // regis struct {
    //     field pop1;
    //     field pop2;
    // } multi;
    regis multi = setcomplex();
    multi.buf[0] = 0xF0;
    // multi.pop1 = setfield(37, 3, 50, 50);
    // multi.pop2 = setfield(37, 3, 50, 25);
    // field face = setfield(37, 3, 50, 50);
    // datacols(face, 3);
    globl = 0xFF;
    gameloop(&multi);
    // gameloop(&multi.pop1);
    // gameloop(&multi.pop1);
    #if DEBUG 
    outfield(&multi.pop[0], "outfield.txt");
    // outfield(&face, "outfield.txt");
    #endif 
    free(glob);

    return 0;           // exit the program with success status
}
