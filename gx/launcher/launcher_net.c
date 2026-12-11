#include <switch.h>
#include <curl/curl.h>

static int net_ready, net_refs;

int gx_launcher_net_init(void)
{
	if (net_refs > 0) {
		net_refs++;
		return 1;
	}
	if (R_FAILED(socketInitializeDefault()))
		return 0;
	if (curl_global_init(CURL_GLOBAL_DEFAULT) != CURLE_OK)
		return 0;
	{
		NifmRequest req;

		if (R_SUCCEEDED(nifmCreateRequest(&req, true))) {
			Result rc = nifmRequestSubmitAndWait(&req);

			nifmCloseRequest(&req);
			if (R_FAILED(rc))
				return 0;
		}
	}
	net_ready = 1;
	net_refs = 1;
	return 1;
}

void gx_launcher_net_shutdown(void)
{
	if (!net_ready || net_refs <= 0)
		return;
	if (--net_refs > 0)
		return;
	curl_global_cleanup();
	socketExit();
	net_ready = 0;
}