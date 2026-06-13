#ifdef _WIN32
#include <windows.h>
#include <windowsx.h>
#else
#include <sys/time.h>
#include <time.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include "SDL2/SDL.h"
#include "SDL2/SDL_mixer.h"
#include "sound.h"

#include "bitmaps.h"
#include "sprites.h"
#include "tiles.h"

#include "mog.h"

#include "debug.h"

extern void DebugReport(void);

int SCREEN_X = 640;
int SCREEN_Y = 400;
int COLOUR_DEPTH = 8;

#define TRANSPARANT_COLOR (0)

bool fullscreen = true;

// Redrawing constant
int REDRAWING_PERIOD = 40;

// Frames per second counter
float frames_per_sec = 0.0;
int frames_per_sec_tmp = 0;
int init_time = 0;

// Paths
#if defined(__VITA__)
char *default_g_path = DATA_DIR "graphics/original/";
char *default_s_path = DATA_DIR "sound/original/";
#else
char *default_g_path = "graphics/original/";
char *default_s_path = "sound/original/";
#endif
char **g_paths = 0;
int n_g_paths = 0, act_g_path = 0;
char *g_path = 0;
char **s_paths = 0;
int n_s_paths = 0, act_s_path = 0;
char *s_path = 0;

extern int music_volume, sfx_volume;
extern int fighting_demon;


void pause(unsigned int time)
{
	unsigned int initt = SDL_GetTicks();

	while((SDL_GetTicks() - initt) < time);
} 


/* Pantalla: */ 
SDL_Window *window = NULL;
SDL_Renderer *renderer = NULL;

SDL_Surface *screen;
SDL_Texture *screen_texture = NULL;
Uint32 palette_32[256];

bool use_joystick = false;
#if defined(USE_JOYSTICK)
SDL_Joystick *joystick = NULL;
#endif

void Render();
void InitRenderBuffers();

SDL_Surface* initializeSDL(int flags);
void finalizeSDL();

#ifdef _WIN32
int PASCAL WinMain( HINSTANCE hInstance, HINSTANCE hPrevInstance,
                    LPSTR lpCmdLine, int nCmdShow)
{
#else
int main(int argc, char** argv)
{
#endif
	printf("Maze of Galious v0.63\n");

	int time, act_time;
	SDL_Event event;
    bool quit = false;

	screen = initializeSDL((fullscreen ? SDL_WINDOW_FULLSCREEN : 0));

	if (screen == 0) {
		return 0;
	}
	
	time= init_time = SDL_GetTicks();

	GameInit(SCREEN_X, SCREEN_Y);

	SDL_FillRect(screen, NULL, 0);
	while (!quit) {
	
		while(SDL_PollEvent(&event)) {
            switch(event.type) {
			
                // grab keyboard events 
                case SDL_KEYDOWN:
#ifdef __APPLE__
                    // different quit shortcut on OSX: apple+Q
                    if (event.key.keysym.sym == SDL_SCANCODE_Q) {
                        SDLMod modifiers;
                        modifiers = SDL_GetModState();
                        if ((modifiers&KMOD_META) != 0) {
                            quit = true;
                        }
                    }
#endif
#ifdef _WIN32
                    // different quit shortcut on WIN32: ALT+F4
                    if (event.key.keysym.sym == SDL_SCANCODE_F4) {
                        SDLMod modifiers;
                        modifiers = SDL_GetModState();
                        if ((modifiers&KMOD_ALT) != 0) {
                            quit = true;
                        }
                    }
#endif
                    // default quit: F12
                    if (event.key.keysym.sym == SDL_SCANCODE_F12) {
                        quit = true;
                    } /* if */
										

/*
FIXME: the code below is a big copy/paste; it should be in a separate function in stead
*/

#ifdef __APPLE__
                    if (event.key.keysym.sym == SDL_SCANCODE_F) {
                        SDLMod modifiers;
                        modifiers = SDL_GetModState();
                        if ((modifiers&KMOD_META) != 0) {
							fullscreen = (fullscreen ? false : true);
							SDL_QuitSubSystem(SDL_INIT_VIDEO);
							SDL_InitSubSystem(SDL_INIT_VIDEO);
							
							if (SDL_WasInit(SDL_INIT_VIDEO)) {
								screen = SDL_SetVideoMode(SCREEN_X, SCREEN_Y, COLOUR_DEPTH, SDL_HWPALETTE|(fullscreen ? SDL_FULLSCREEN : 0));
								
								if (screen == NULL) {
									output_debug_message("Couldn't set %ix%ix%i", SCREEN_X, SCREEN_Y, COLOUR_DEPTH);
									if (fullscreen) {
										output_debug_message( ",fullscreen,");
									}
									output_debug_message(" video mode: %s\n", SDL_GetError ());
									quit = true;
								} else {
									output_debug_message( "Set the video resolution to: %ix%ix%i",
										SDL_GetVideoSurface()->w, SDL_GetVideoSurface()->h,
										SDL_GetVideoSurface()->format->BitsPerPixel);
									if (fullscreen) {
										output_debug_message( ",fullscreen");
									}
									output_debug_message("\n");
								}
												
								SDL_WM_SetCaption("Maze of Galious v0.63", 0);
								get_palette();
							} else {
								quit = true;
							}
                        } // if
                    } // if
#else
                    if (event.key.keysym.sym == SDL_SCANCODE_RETURN)
                    {
						if (IsAltPressed2()) {
							fullscreen = !fullscreen;
							SDL_SetWindowFullscreen(window, fullscreen ? SDL_WINDOW_FULLSCREEN : 0);
							if (fullscreen) {
								SDL_ShowCursor(SDL_DISABLE);
							}
                        }
                    }
#endif
				
					// Change graphic set with either F10 or 9 (F10 is already used in OSX)
					if (event.key.keysym.sym == SDL_SCANCODE_F10 || event.key.keysym.sym == SDL_SCANCODE_9) {

						act_g_path++;
						if (act_g_path >= n_g_paths) {
							act_g_path = 0;
						}
						
						g_path = g_paths[act_g_path];
						ReleaseGraphics();
						ReloadGraphics(SCREEN_X, SCREEN_Y);
						guardar_configuracion("MoG.cfg");
						
						if (fighting_demon != 0) {
							redo_demonintro(fighting_demon, 0, SCREEN_X, SCREEN_Y);
						}
					} 

					// Change sound set with either F11 or 0 (F10 is already used in OSX)
					if (event.key.keysym.sym == SDL_SCANCODE_F11 || event.key.keysym.sym == SDL_SCANCODE_0) {

						act_s_path++;
						if (act_s_path >= n_s_paths) {
							act_s_path = 0;
						}
						
						s_path = s_paths[act_s_path];
						ReleaseSound(false);
						ReloadSound();
						music_recovery();
						guardar_configuracion("MoG.cfg");
						Mix_VolumeMusic(music_volume);
						SetSFXVolume(sfx_volume);
					}

					if (event.key.keysym.sym == SDL_SCANCODE_D) {
						write_debug_report("debug-report.txt");
					} 
                    break;

                // quit game and close window 
                case SDL_QUIT:
                    quit = true;
                    break;
            }
        }
		
		// game main loop
		act_time = SDL_GetTicks();
        if (!quit && act_time - time >= REDRAWING_PERIOD) {
            int max_frame_step = 10;
            do {
                time += REDRAWING_PERIOD;
                if ((act_time - time) > 10 * REDRAWING_PERIOD) {
                    time = act_time;
				}

				Render();

				frames_per_sec_tmp++;
				
                act_time = SDL_GetTicks();
                max_frame_step--;
            } while (act_time - time >= REDRAWING_PERIOD && max_frame_step > 0);

        }
        if ((act_time - init_time) >= 1000) {
            frames_per_sec = frames_per_sec_tmp;
            frames_per_sec_tmp = 0;
            init_time = act_time;
        }
		
		SDL_Delay(1);
	}

	finalizeSDL();

	return 0;
}


SDL_Surface* initializeSDL(int moreflags)
{
	const char *VideoName;
	SDL_Surface *screen;

	if (SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO) < 0) {
		return 0;
	}

	output_debug_message( "Initializing SDL video subsystem.\n");

	if ((SDL_Init(SDL_INIT_VIDEO)) == -1) {
		output_debug_message( "Couldn't initialize video subsystem: %s\n", SDL_GetError());
		exit(-1);
	}

	VideoName = SDL_GetCurrentVideoDriver();

    output_debug_message( "SDL driver used: %s\n", VideoName);
    // Set the environment variable SDL_VIDEODRIVER to override
    // For Linux: x11 (default), dga, fbcon, directfb, svgalib,
    //            ggi, aalib
    // For Windows: directx (default), windib
	output_debug_message( "SDL video subsystem initialized.\n");

	output_debug_message( "Initializing SDL audio subsystem.\n");

	if ((SDL_InitSubSystem(SDL_INIT_AUDIO)) == -1) {
	  output_debug_message( "Couldn't initialize audio subsystem: %s\n", SDL_GetError());
	  exit(-1);
	}
	output_debug_message( "SDL audio subsystem initialized.\n");

	#if defined(USE_JOYSTICK)
	use_joystick = true;
	#endif

	if(use_joystick) {
		if ((SDL_InitSubSystem(SDL_INIT_JOYSTICK)) == -1) {
			output_debug_message( "Couldn't initialize joystick subsystem: %s\n", SDL_GetError());
			exit(-1);
		}

		if (SDL_NumJoysticks() > 0) {
			joystick = SDL_JoystickOpen(0);
			if (joystick) {
				output_debug_message( "Joystick detected: %s\n", SDL_JoystickName(0));
			}
		}
		SDL_JoystickEventState(SDL_ENABLE);
	}

	atexit(SDL_Quit);
	
	Sound_initialization();

	pause(1000);

	window = SDL_CreateWindow("Maze of Galious v0.63", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, SCREEN_WIDTH, SCREEN_HEIGHT, 0);
	if (window == NULL) {
		output_debug_message( "Couldn't create window: %s\n", SDL_GetError());
		exit(-1);
	}

	renderer = SDL_CreateRenderer(window, -1, 0);
	if (renderer == NULL) {
		SDL_DestroyWindow(window);
		output_debug_message( "Couldn't create renderer: %s\n", SDL_GetError());
		exit(-1);
	}

	SDL_RenderSetLogicalSize(renderer, SCREEN_X, SCREEN_Y);
	screen = SDL_CreateRGBSurface(0, SCREEN_X, SCREEN_Y, 8, 0, 0, 0, 0);

	if (screen == NULL) {
		output_debug_message( "Couldn't set %ix%ix%i", SCREEN_X, SCREEN_Y, COLOUR_DEPTH);
	    if (fullscreen) {
			output_debug_message( ",fullscreen,");
	    }
		output_debug_message(" video mode: %s\n", SDL_GetError ());
	    exit(-1);
	} else {
	    output_debug_message( "Set the video resolution to: %ix%ix%i",
				 SCREEN_X, SCREEN_Y,
				 screen->format->BitsPerPixel);
	    if (fullscreen) {
			output_debug_message( ",fullscreen");
		}
	    output_debug_message("\n");
    }

	screen_texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, SCREEN_X, SCREEN_Y);
	if (screen_texture == NULL) {
		output_debug_message("Couldn't create screen texture: %s\n", SDL_GetError());
		exit(-1);
	}

	InitRenderBuffers();
	
	if (fullscreen) {
		SDL_ShowCursor(SDL_DISABLE);
	}
	
	return screen;
}

void finalizeSDL()
{
	ReleaseSound(true);
	ReleaseGraphics();
	Sound_release();
	SDL_Quit();
}

