/* Helpers newer libstdc++ headers call; kept tiny like Wood's crtsmall.cpp. */
#include <nds.h>
static void Halt(void) { while(true) swiWaitForVBlank(); }
namespace std
{
  void __throw_out_of_range_fmt(const char*,...) { Halt(); }
  void __throw_bad_array_new_length(void) { Halt(); }
  void __throw_bad_function_call(void) { Halt(); }
  void __throw_invalid_argument(const char*) { Halt(); }
}
void operator delete(void* p,unsigned int) { ::operator delete(p); }
void operator delete[](void* p,unsigned int) { ::operator delete[](p); }
