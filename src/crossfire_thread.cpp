
#include <string>
#include <iostream>
#include <pybind11/pybind11.h>
#include <thread>

#include <cstring>
#include <vector>

#include "xcrsf/crossfire.h"
#include <mutex>

namespace py = pybind11;

std::thread* xcrsf_thread = 0;
bool terminate_thread = false;
std::mutex mut;

int channels[16];
bool connected = false;

void thread_function(std::string device) {

   std::cout << "Thread: " << device << std::endl;

   auto crossfire = crossfire::XCrossfire(device.c_str());
   if (crossfire.open_port()) { std::printf("Port opened...\n"); }
   std::this_thread::sleep_for(std::chrono::milliseconds(500));

   while (!terminate_thread) {
       while (!crossfire.is_paired() && !terminate_thread) {
           std::printf("Waiting for reconnect...\n");
           connected = false;
           auto _ = crossfire.open_port();
           std::this_thread::sleep_for(std::chrono::milliseconds(1000));
       }

       std::printf("Remote connected!\n");
       while (crossfire.is_paired() && !terminate_thread) {
	   connected = true;
           const auto channels_payload = crossfire.get_channel_state();
           // locks to feed channel values
           std::lock_guard<std::mutex> lock(mut);
           for (int i = 0; i < 16; i++) {
               if (channels_payload.front() != 0) { 
		 channels[i] = channels_payload[i];
	       }
           }
           //const auto _ = crossfire.set_telemetry_battery(11.8, 25, 1200, 96);
           //std::this_thread::sleep_for(std::chrono::milliseconds(25));
       }
   }

   if (crossfire.close_port()) { std::printf("Port closed...\n"); }

}

bool is_connected(){
   std::lock_guard<std::mutex> lock(mut);
   return connected;
}

int read_channel(int i) {
   std::lock_guard<std::mutex> lock(mut);
   return channels[i];
}

// The C++ function that accepts a C-style string parameter
void init(const char* device) {
    std::cout << "xcrsf native C++ initialize with device: " << device << std::endl;

    xcrsf_thread = new std::thread(thread_function, std::string(device) );
}

void close_xcrsf() {
    terminate_thread = true;
    xcrsf_thread->join();
    delete xcrsf_thread;
    std::cout << "xcrsf native C++ closed." << std::endl;
}

// The binding code
PYBIND11_MODULE(xcrsf_native, m) {
    m.doc() = "pybind11 xcrsf library"; // Optional module docstring

    m.def("init", &init, "A function that initialize xcrsf library on a serial device.");
    m.def("isConnected", &is_connected, "Tells if the port is connected to a receiver and get xcrsf frames");
    m.def("readChannel", &read_channel, "Read RC channel");
    m.def("close", &close_xcrsf, "A function that close xcrsf library");
}
