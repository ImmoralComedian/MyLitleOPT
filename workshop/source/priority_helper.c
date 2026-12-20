/* One-shot broker: High job and base15 for its suspended primary thread.
   No Realtime, process launches, persistent policy changes or polling. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
static JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits;
static JOBOBJECT_BASIC_PROCESS_ID_LIST members;
static TOKEN_PRIVILEGES wanted,previous;
typedef LONG (NTAPI *SET_THREAD)(HANDLE,ULONG,PVOID,ULONG);
typedef ULONG (WINAPI *STATUS_ERROR)(LONG);
static int valid_name(const WCHAR *name) {
 const WCHAR *prefix=L"Local\\MyLitleOPT.Priority.";
 while(*prefix)if(*name++!=*prefix++)return 0;
 for(unsigned i=0;i<32;++i,++name)
  if(!((*name>=L'0'&&*name<=L'9')||(*name>=L'a'&&*name<=L'f')))return 0;
 return *name==0;
}
static DWORD configure(const WCHAR *name,DWORD tid) {
 HANDLE job=OpenJobObjectW(JOB_OBJECT_QUERY|JOB_OBJECT_SET_ATTRIBUTES,FALSE,name);
 HANDLE token=0,thread=0;DWORD result=0,bytes=sizeof(previous);BOOL enabled=FALSE;
 if(!job)return GetLastError();
 if(!QueryInformationJobObject(job,JobObjectExtendedLimitInformation,&limits,sizeof(limits),0)
    ||!QueryInformationJobObject(job,JobObjectBasicProcessIdList,&members,sizeof(members),0)){
  result=GetLastError();goto finish;
 }
 if(members.NumberOfAssignedProcesses!=1||members.NumberOfProcessIdsInList!=1
    ||limits.BasicLimitInformation.LimitFlags!=0x2408||limits.BasicLimitInformation.ActiveProcessLimit!=4){result=ERROR_INVALID_DATA;goto finish;}
 thread=OpenThread(THREAD_QUERY_INFORMATION|THREAD_SET_INFORMATION,FALSE,tid);
 if(!thread){result=GetLastError();goto finish;}
 if(GetProcessIdOfThread(thread)!=(DWORD)members.ProcessIdList[0]){result=ERROR_INVALID_DATA;goto finish;}
 HMODULE nt=GetModuleHandleW(L"ntdll.dll");
 SET_THREAD set_thread=(SET_THREAD)GetProcAddress(nt,"NtSetInformationThread");
 STATUS_ERROR status_error=(STATUS_ERROR)GetProcAddress(nt,"RtlNtStatusToDosError");
 if(!set_thread||!status_error){result=ERROR_PROC_NOT_FOUND;goto finish;}
 if(!OpenProcessToken(GetCurrentProcess(),TOKEN_ADJUST_PRIVILEGES|TOKEN_QUERY,&token)
    ||!LookupPrivilegeValueW(0,L"SeIncreaseBasePriorityPrivilege",&wanted.Privileges[0].Luid)){
  result=GetLastError();goto finish;
 }
 wanted.PrivilegeCount=1;wanted.Privileges[0].Attributes=SE_PRIVILEGE_ENABLED;SetLastError(0);
 if(!AdjustTokenPrivileges(token,FALSE,&wanted,sizeof(previous),&previous,&bytes)
    ||GetLastError()){result=GetLastError();goto finish;}
 enabled=TRUE;
 limits.BasicLimitInformation.LimitFlags|=JOB_OBJECT_LIMIT_PRIORITY_CLASS;
 limits.BasicLimitInformation.PriorityClass=HIGH_PRIORITY_CLASS;
 if(!SetInformationJobObject(job,JobObjectExtendedLimitInformation,&limits,sizeof(limits))){result=GetLastError();goto finish;}
 /* ThreadActualBasePriority(25), absolute variable-priority15; ordinary Win32
    relative setters are capped by the job. Verify the result before resuming. */
 LONG priority=15;LONG status=set_thread(thread,25,&priority,sizeof(priority));
 if(status<0){result=status_error(status);goto finish;}
 if(GetThreadPriority(thread)!=THREAD_PRIORITY_HIGHEST)result=ERROR_INVALID_DATA;
finish:
 if(enabled)AdjustTokenPrivileges(token,FALSE,&previous,0,0,0);
 if(thread)CloseHandle(thread);if(token)CloseHandle(token);CloseHandle(job);return result;
}
void mlo_entry(void) {
 int n=0;WCHAR **args=CommandLineToArgvW(GetCommandLineW(),&n);DWORD result=ERROR_INVALID_PARAMETER;
 if(args&&n==3&&valid_name(args[1])){
  DWORD tid=0;const WCHAR *p=args[2];
  while(*p>=L'0'&&*p<=L'9'&&tid<100000000)tid=tid*10+(*p++-L'0');
  if(!*p&&tid)result=configure(args[1],tid);
 }
 if(args)LocalFree(args);ExitProcess(result);
}
