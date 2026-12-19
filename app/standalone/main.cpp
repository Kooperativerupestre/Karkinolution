#include <app/logger.hpp>
#include <app/run_app.hpp>
#include <exception>
#include <future>
#include <iostream>
#include <karkinolution/logger.hpp>
#include <karkinolution/networking/server_side/run_server.hpp>
#include <thread>

int main() {
	std::promise<void> ready;
	std::future<void>  ready_future = ready.get_future();

	std::jthread server_thread([&ready](std::stop_token token) {
		try {
			Karkinolution::Networking::ServerSide::run_server(token, [&ready] {
				ready.set_value();
			});
		} catch (...) {
			try {
				ready.set_exception(std::current_exception());
			} catch (...) {}
		}
	});

	try {
		ready_future.get(); // waits until the server loop is running
	} catch (const std::exception &error) {
		std::cerr << "Server failed to start: " << error.what() << '\n';
		KApp::app_logger.shutdown();
		Karkinolution::logger.shutdown();
		return 1;
	}

	KApp::run_app(); // main thread, returns when the window closes

	server_thread.request_stop();
	server_thread.join();

	KApp::app_logger.shutdown();
	Karkinolution::logger.shutdown();
	return 0;
}