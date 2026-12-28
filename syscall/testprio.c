#include "kernel/types.h"
#include "user/user.h"

void
busy_work(int loops)
{
 volatile int x = 0;
 for(int i = 0; i < loops; i++){
  x += i;
 }
}

int
main(void)
{
 int prios[3] = {9, 5, 1}; //9=low, 5=mediate, 1=high
 char *labels[3] = {"LOW ", "MED ", "HIGH"};

 setpriority(getpid(), 1);
 printf("=== Demo Priority Scheduling (1=Highest, 10=Lowest) ===\n");

 for(int i = 0; i < 3; i++){
  int pid = fork();
  if(pid ==  0){
   int myprio = getpriority(getpid());
   printf("[START]  Child %s | PID=%d | Priority=%d\n", labels[i], getpid(), myprio);
   busy_work(30000000);
   printf("[FINISH] Child %s | PID=%d | Priority=%d\n", labels[i], getpid(), myprio);
   exit(0);
  }else {
   setpriority(pid, prios[i]);
   printf("[PARENT] Set PID=%d (%s) -> Priority=%d (read: %d)\n", pid, labels[i], prios[i], getpriority(pid));
  }
 }

setpriority(getpid(), 10);

 for(int i = 0; i < 3; i++) {
 wait(0);
 }

printf("=== All Process Executed! ===\n");
exit(0);
}
