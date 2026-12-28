/* removal.h - an app of ours has the unit take it off again: nothing else can, when it came in a VBF and not by Homebrew.
 *
 * The unit's own app manager, QtArbiter.exe, does it: IPI_QtArbiter::NotifyInstall(2, { "0x<ID>", "" }) of IPILib.dll, the request
 * that the unit's OTAManager.exe sends too. It stops the app, deletes \HDD3\Qt\<ID> with its data, and takes it out of its list.
 * How it is asked was found out by aaayd (SPAppstore, docs/qtarbiter.md), where Homebrew has removed OTHER apps in a car this way.
 * That an app asks for itself has not been tried in a car.
 *
 * Asked at the very end of the program, when the driver display, the decoder and the car's CarPlay are as they were: the app is not there
 * any more to put them right. Then the program ends, as one that runs from the folder is in the way.
 *
 * It gives no answer. So a mark is left in the data folder, which goes with it. A start that finds it knows that it was refused.
 *
 * To be included after dll_load, dll_function, thread_start and LOG are there. */
#pragma once

typedef struct { int (*ask)(int, void *); unsigned info[4]; volatile int result; } vy_request;

static DWORD vy_asks(void *p) { vy_request *r = (vy_request *)p; r->result = r->ask(2, r->info); return 0; }      /* it destroys the two texts itself */

static void vy_mark_path(wchar_t *w, const wchar_t *data) { wsprintfW(w, L"%sremove-try", data); }

/* data: the app's data folder, with a \ at its end. 1: the last start asked, and the app is still here. Said once */
static int vy_was_refused(const wchar_t *data)
{
  wchar_t w[320];
  vy_mark_path(w, data);
  if (!ihu_file_exists(w)) return 0;
  DeleteFileW(w);
  LOG("[remove] the unit was asked to take this app off, and has not done it");
  return 1;
}

/* id: as the folder is called, "0x000000E7", with capital digits. 1: the unit has taken the request */
static int vy_remove(const wchar_t *id, const wchar_t *data)
{
  static unsigned room[512];                           /* 0x600 bytes are enough for IPILib's object */
  static vy_request r;                                 /* static: the call may never come back */
  wchar_t w[320];
  vy_mark_path(w, data);
  HANDLE h = CreateFileW(w, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
  if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
  HANDLE std = dll_load("NStandardLib.dll"), ipi = dll_load("IPILib.dll");
  if (!std || !ipi) { LOG("[remove] the unit's libraries for it are not there"); return 0; }
  void *(*text)(void *, const wchar_t *) = (void *(*)(void *, const wchar_t *))dll_function(std, "??0NString@@QAA@PB_W@Z");
  void *(*have)(void) = (void *(*)(void))dll_function(ipi, "?GetInstance@IPI_ExternalInterface@@KAPAV1@XZ");
  void (*make)(void *) = (void (*)(void *))dll_function(ipi, "??_FIPI_ExternalInterface@@QAAXXZ");
  r.ask = (int (*)(int, void *))dll_function(ipi, "?NotifyInstall@IPI_QtArbiter@@SA?AW4IPI_RESULT@@W4IPI_QTARBITER_INSTALL_TYPE@@UIPI_QTARBITER_INSTALL_INFO@@@Z");
  if (!text || !have || !make || !r.ask) { LOG("[remove] the unit's libraries lack a function for it"); return 0; }
  if (!have()) make(room);
  if (!have()) { LOG("[remove] no way to talk to the unit"); return 0; }
  text(&r.info[0], id);
  text(&r.info[2], L"");
  r.result = -1;
  h = thread_start("remove", vy_asks, &r, 0, 251);
  if (!h) return 0;
  int back = WaitForSingleObject(h, 15000) == WAIT_OBJECT_0;
  LOG("[remove] QtArbiter was asked to remove %S: %s, %x", id, !back ? "no answer" : r.result ? "NOT taken" : "taken", (unsigned)r.result);
  return back && r.result == 0;
}
