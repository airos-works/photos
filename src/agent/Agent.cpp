// launch_daemon passes the USB nodes and volume roots that just appeared.
#include "platform/CameraSource.h"

#include <Application.h>
#include <FindDirectory.h>
#include <Path.h>
#include <Roster.h>

#include <strings.h>

#include <cstdio>
#include <cstring>

using namespace photos;

static const char* kAgentSignature = "application/x-vnd.airos-Photos-Agent";
static const char* kPhotosSignature = "application/x-vnd.airos-Photos";


static bool
OpenOnConnect()
{
	BPath path;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &path) != B_OK
		|| path.Append("Photos/agent") != B_OK)
		return true;
	FILE* file = fopen(path.Path(), "r");
	if (file == NULL)
		return true;
	bool open = true;
	char line[256];
	while (fgets(line, sizeof(line), file) != NULL) {
		char name[64], value[64];
		if (line[0] == '#' || sscanf(line, "%63s %63s", name, value) != 2)
			continue;
		if (strcmp(name, "open_on_connect") == 0) {
			open = !(strcasecmp(value, "false") == 0
				|| strcasecmp(value, "off") == 0
				|| strcasecmp(value, "no") == 0
				|| strcmp(value, "0") == 0);
		}
	}
	fclose(file);
	return open;
}


int
main(int argc, char** argv)
{
	if (argc < 2 || !OpenOnConnect())
		return 0;

	BApplication agent(kAgentSignature);
	if (agent.InitCheck() != B_OK || be_roster->IsRunning(kPhotosSignature))
		return 0;

	// Use the same camera keys and duplicate-name handling as the Photos UI.
	CameraWatcher cameras{BMessenger()};
	if (cameras.Start() != B_OK)
		return 1;
	for (int i = 1; i < argc; i++) {
		CameraInfo info;
		if (!cameras.CameraAtPath(argv[i], info))
			continue;

		BMessage arrived(kMsgCameraArrived);
		arrived.AddString("key", info.key.c_str());
		arrived.AddString("name", info.name.c_str());
		arrived.AddInt32("kind", info.kind);
		arrived.AddBool("launch", true);
		return be_roster->Launch(kPhotosSignature, &arrived) == B_OK ? 0 : 1;
	}
	return 0;
}
