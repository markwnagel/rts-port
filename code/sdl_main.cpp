/*
 * sdl_main.cpp - entry point for SDL2 builds.
 *
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 *
 * Opens the platform layer, then runs the original WinMain (startup.cpp)
 * with the command line rebuilt from argv. Everything Windows-specific that
 * WinMain does is emulated in compat/win32/.
 */
#include "function.h"
#include "platform.h"

int PASCAL WinMain(HINSTANCE instance, HINSTANCE, char *command_line, int command_show);

int main(int argc, char *argv[])
{
	setvbuf(stdout, NULL, _IONBF, 0);	// the original printed some messages

	if (!Platform_Init("Real-time strategy (1996 Westwood source port)")) {
		return 1;
	}

	/* The original got one string with the arguments after the program name. */
	static char command_line[2048];
	command_line[0] = 0;
	for (int i = 1; i < argc; i++) {
		if (strlen(command_line) + strlen(argv[i]) + 2 >= sizeof(command_line)) break;
		if (i > 1) strcat(command_line, " ");
		strcat(command_line, argv[i]);
	}

	static int instance_token;
	int result = WinMain((HINSTANCE)&instance_token, 0, command_line, SW_SHOW);
	Platform_Shutdown();
	return result;
}
