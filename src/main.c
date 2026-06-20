#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>

#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>

#define WINDOW_WIDTH 600
#define WINDOW_HEIGHT 600
#define SQUARE_SIZE (WINDOW_WIDTH / 8)

typedef enum {
    PIECE_NONE = 0,
    PIECE_PAWN,
    PIECE_KNIGHT,
    PIECE_BISHOP,
    PIECE_ROOK,
    PIECE_QUEEN,
    PIECE_KING
} PieceType;

typedef struct {
    PieceType type;
    bool isWhite;
    uint8_t row;
    uint8_t column;
    bool hasMoved;
    bool enPassant; 
} Piece;

static Piece board[8][8];
static bool is_flipped = false;

static int selected_row = -1;
static int selected_col = -1;
static bool is_piece_selected = false;

void cleanup(SDL_Window* window, SDL_Renderer* renderer, SDL_Texture* boardTexture, SDL_Texture* piecesTexture) {
    if (boardTexture) SDL_DestroyTexture(boardTexture);
    if (piecesTexture) SDL_DestroyTexture(piecesTexture);
    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);
    IMG_Quit();
    SDL_Quit();
}

void initialise_board(void) {
    PieceType back_row[8] = {
        PIECE_ROOK, PIECE_KNIGHT, PIECE_BISHOP, PIECE_QUEEN, 
        PIECE_KING, PIECE_BISHOP, PIECE_KNIGHT, PIECE_ROOK
    };

    for (uint8_t col = 0; col < 8; col++) {
        board[0][col] = (Piece){.type = back_row[col], .isWhite = false, .row = 0, .column = col};
        board[1][col] = (Piece){.type = PIECE_PAWN,    .isWhite = false, .row = 1, .column = col};

        board[6][col] = (Piece){.type = PIECE_PAWN,    .isWhite = true, .row = 6, .column = col};
        board[7][col] = (Piece){.type = back_row[col], .isWhite = true, .row = 7, .column = col};
    }

}

void handle_click(int mouse_x, int mouse_y) {
    int clicked_col = mouse_x / SQUARE_SIZE;
    int clicked_row = mouse_y / SQUARE_SIZE;

    if (is_flipped) {
        clicked_row = 7 - clicked_row;
        clicked_col = 7 - clicked_col;
    }

    if (!is_piece_selected) {
        if (board[clicked_row][clicked_col].type != PIECE_NONE) {
            selected_row = clicked_row;
            selected_col = clicked_col;
            is_piece_selected = true;
        }
    } else {
        if (clicked_row == selected_row && clicked_col == selected_col) {
            is_piece_selected = false;
        } else {
            board[clicked_row][clicked_col] = board[selected_row][selected_col];
            board[clicked_row][clicked_col].row = clicked_row;
            board[clicked_row][clicked_col].column = clicked_col;
            board[clicked_row][clicked_col].hasMoved = true;

            board[selected_row][selected_col] = (Piece){.type = PIECE_NONE};
            is_piece_selected = false;
        }
    }
}

void render_board(SDL_Renderer* renderer, SDL_Texture* boardTexture, SDL_Texture* piecesTexture, SDL_Rect* boardRect) {    
    SDL_SetRenderDrawColor(renderer, 245, 245, 220, 255);
    SDL_RenderClear(renderer);
    
    SDL_RendererFlip flip_mode = is_flipped ? (SDL_FLIP_HORIZONTAL | SDL_FLIP_VERTICAL) : SDL_FLIP_NONE;
    SDL_RenderCopyEx(renderer, boardTexture, NULL, boardRect, 0.0, NULL, flip_mode);

    int texture_width, texture_height;
    SDL_QueryTexture(piecesTexture, NULL, NULL, &texture_width, &texture_height);
    int piece_w = texture_width / 6;
    int piece_h = texture_height / 2;

    int sprite_map[] = {
        [PIECE_QUEEN]  = 0,
        [PIECE_KING]   = 1,
        [PIECE_ROOK]   = 2,
        [PIECE_KNIGHT] = 3,
        [PIECE_BISHOP] = 4,
        [PIECE_PAWN]   = 5
    };

    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            Piece current = board[r][c];
            if (current.type == PIECE_NONE) continue;

            SDL_Rect srcRect = {
                .x = sprite_map[current.type] * piece_w,
                .y = (current.isWhite ? 1 : 0) * piece_h,
                .w = piece_w,
                .h = piece_h
            };

            int display_row = is_flipped ? (7 - r) : r;
            int display_col = is_flipped ? (7 - c) : c;

            SDL_Rect dstRect = {
                .x = display_col * SQUARE_SIZE,
                .y = display_row * SQUARE_SIZE,
                .w = SQUARE_SIZE,
                .h = SQUARE_SIZE
            };

            SDL_RenderCopy(renderer, piecesTexture, &srcRect, &dstRect);
        }
    }

    if (is_piece_selected) {
        int display_row = is_flipped ? (7 - selected_row) : selected_row;
        int display_col = is_flipped ? (7 - selected_col) : selected_col;
        
        SDL_Rect highlightRect = {
            .x = display_col * SQUARE_SIZE,
            .y = display_row * SQUARE_SIZE,
            .w = SQUARE_SIZE,
            .h = SQUARE_SIZE
        };
        SDL_SetRenderDrawColor(renderer, 0, 255, 0, 100);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_RenderFillRect(renderer, &highlightRect);
    }

    SDL_RenderPresent(renderer);
}

int main(int argc, char* argv[]) {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        printf("SDL could not initialize! SDL_Error: %s\n", SDL_GetError());
        return 1;
    }

    if (!(IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG)) {
        printf("SDL_image could not initialize! SDL_image Error: %s\n", IMG_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow(
        "cChess",
        SDL_WINDOWPOS_UNDEFINED,
        SDL_WINDOWPOS_UNDEFINED,
        WINDOW_WIDTH,
        WINDOW_HEIGHT,
        SDL_WINDOW_SHOWN
    );

    if (!window) {
        printf("Window could not be created! SDL_Error: %s\n", SDL_GetError());
        cleanup(NULL, NULL, NULL, NULL);
        return 1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!renderer) {
        printf("Renderer could not be created! SDL_Error: %s\n", SDL_GetError());
        cleanup(window, NULL, NULL, NULL);
        return 1;
    }

    SDL_Surface* boardLoadedSurface = IMG_Load("assets/board.png");
    if (!boardLoadedSurface) {
        printf("Unable to load image! SDL_image Error: %s\n", IMG_GetError());
        cleanup(window, renderer, NULL, NULL);
        return 1;
    }

    SDL_Texture* boardTexture = SDL_CreateTextureFromSurface(renderer, boardLoadedSurface);
    SDL_FreeSurface(boardLoadedSurface);
    if (!boardTexture) {
        printf("Unable to create texture! SDL_Error: %s\n", SDL_GetError());
        cleanup(window, renderer, NULL, NULL);
        return 1;
    }

    SDL_Surface* piecesLoadedSurface = IMG_Load("assets/pieces.png");
    if (!piecesLoadedSurface) {
        printf("Unable to load pieces image! SDL_image Error: %s\n", IMG_GetError());
        cleanup(window, renderer, boardTexture, NULL);
        return 1;
    }

    SDL_Texture* piecesTexture = SDL_CreateTextureFromSurface(renderer, piecesLoadedSurface);
    SDL_FreeSurface(piecesLoadedSurface);
    if (!piecesTexture) {
        printf("Unable to create pieces texture! SDL_Error: %s\n", SDL_GetError());
        cleanup(window, renderer, boardTexture, piecesTexture);
        return 1;
    }

    SDL_Rect boardRect = {
        .x = 0,
        .y = 0,
        .w = WINDOW_WIDTH,
        .h = WINDOW_HEIGHT
    };

    // Game Logic
    initialise_board();


    SDL_Event event;
    bool quit = false;
    while (!quit) {
        while (SDL_PollEvent(&event) != 0) {
            if (event.type == SDL_QUIT) {
                quit = true;
            } else if (event.type == SDL_MOUSEBUTTONDOWN) {
                if (event.button.button == SDL_BUTTON_LEFT) {
                    handle_click(event.button.x, event.button.y);
                }
            } else if (event.type == SDL_KEYDOWN) {
                if (event.key.keysym.sym == SDLK_SPACE) {
                    is_flipped = !is_flipped;
                }
            }
        }
        render_board(renderer, boardTexture, piecesTexture, &boardRect);
    }

    cleanup(window, renderer, boardTexture, piecesTexture);
    return 0;
}