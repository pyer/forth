#include <stdio.h>
#include <time.h>

int main(void)
{
  time_t t = time(NULL);
  printf("Time is %ds and sizeof(time_t) is %ld bytes\n", t, sizeof(time_t) );
}
