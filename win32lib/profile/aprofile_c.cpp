/*
 * aprofile_c.cpp - stand-ins for profile/aprofile.asm.
 *
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 * The original sampled the instruction pointer from a timer thread to build
 * a function-level profile. That relied on Watcom's map files; modern
 * profilers do the job better, so profiling is off. Start_Profiler and
 * Stop_Profiler stand in for profile/wprofile.cpp, which is not built.
 */
extern "C" {

unsigned ProfileFunctionAddress = 0;

void __cdecl Profile_Init(void) {}
void __cdecl Profile_End(void) {}
void __cdecl New_Profiler_Callback(void) {}
void __cdecl Start_Profiler(void) {}
void __cdecl Stop_Profiler(void) {}

}
