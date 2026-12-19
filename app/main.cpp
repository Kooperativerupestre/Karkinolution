#include "app/aliases.hpp"
#include "app/logger.hpp"
#include "app/run_app.hpp"
#include "app/synchronizer.hpp"


using namespace KApp;

int main() {
	run_app();
	KApp::app_logger.shutdown();
	return 0;
}
