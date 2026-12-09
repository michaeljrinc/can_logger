/*
This program opens a socket on vcan0 and prints out the frame that is sent on the CAN bus
*/
#include <iostream>
#include <iomanip>
#include <cstring>
#include <unistd.h>
#include <net/if.h> /*contains the ifr struct*/
#include <sys/ioctl.h> /*contains ioctl call for kernel requests*/
#include <sys/socket.h> /*contains the generic 'socket()' , 'sockaddr()' and 'bind()' function */
#include <linux/can.h>  /*contains CAN members CAN frame struct, CAN address struct, CAN_RAW, CAN_EFF_MASK*/
#include <linux/can/raw.h>
#include <chrono> /*for timestamps*/
#include <csignal> 
#include <fstream> /*for file stream*/
#include <cerrno>


static volatile sig_atomic_t g_running = 1;
static void handle_siginit(int) { g_running = 0;}


int main() {

    /*create a raw CAN socket
    PF_CAN ---> CAN Protocol Family
    SOCK_RAW with CAN_RAW ---> get raw frames with no protocol layer on top
    */
    int s = socket(PF_CAN, SOCK_RAW, CAN_RAW);
    if (s < 0) {
        perror("socket");
        return 1;
    }

    /*Look up Interface Number for 'vcan0'
    -kernel identifies interfaces by number and not by name
    ifr ---> a struct to ask kernel about a network interface
    
    ifr.ifr_name ---> character array holding interface name
    IFNAMSIZ ---> max name length (need to minus one for null terminator so string is valid)
    
    ioctl ---> general call to kerne
    SIOCGIFINEX ---> 'Get InterFace index' ; the request code that tells ioctl which request it is asking the kernel
    &ifr ---> needs to get pass to know which struct SIOCGIFINEX is referring to
    -after this call, the kernel stores the index number for ifr into its member, ifr.ifr_ifindex (used in next section)
    */
    struct ifreq ifr{};
    std::strncpy (ifr.ifr_name, "vcan0", IFNAMSIZ -1);
    if (ioctl(s,SIOCGIFINDEX, &ifr) < 0)
    {
        perror("ioctl");
        return 1;
    }

    /*attach socket to interface
    addr struct ---> the CAN version of a socket address
    can_family ---> tells the kernel what kind of address it is (CAN socket)
    can_ifindex ---> from previous section, tells which index the interface is

    bind ---> attach socket 's' to address described in 'addr'
        *bind is a generic function for every kind of socket (TCP, UDP, CAN, etc.)
        *its second parameter is a pointer to a generic 'sockaddr', so 'addr' needs to be casted as that in order to pass to the bind function
        *the third parameter needs to specifty size of the address struct, so kernel knows how many bytes to read
    *after it succeeds, read on 's' receives frames from vcan0
    */
    struct sockaddr_can addr{};
    addr.can_family = AF_CAN;
    addr.can_ifindex = ifr.ifr_ifindex;
    if (bind(s,reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        perror("bind"); 
        return 1;
    }

    //opens csv file
    std::ofstream out ("capture.csv");
    out << "timestamp_s,id_hex,dlc,data_hex\n";

    //read blocks until frame arrives, then fills in CAN frame struct
    struct can_frame frame{};
    ssize_t n = 0;

    /*
    sigaction ---> signal action; a POSIX system call to examine and change the action a process takes when it receives a specific signal
        *more reliable than 'signal' since 'signal' restarts blocked calls like 'read', so Ctrl+C won't interrupt it
        *sigaction ---> without the SA_RESTART flag lets read return with EINTR right away
    sa.sa_handler ---> what function should be called once the interpt is called 
    */

    struct sigaction sa{};
    sa.sa_handler = handle_siginit;
    sigaction(SIGINT, &sa, nullptr); 



    while(g_running){
        n = read(s, &frame, sizeof(frame));
        if (n < 0){
            if (errno == EINTR) break;
            perror("read"); 
            return 1;
        }

        auto now = std::chrono::system_clock::now().time_since_epoch();
        double ts = std::chrono::duration<double>(now).count();
        
        //print out frame
        out << std::fixed << std::setprecision(6) << ts << ","    
            << std::hex << (frame.can_id & CAN_EFF_MASK) << ","
            << std::dec << int(frame.can_dlc) << ",";

        for (int i = 0; i < frame.can_dlc; i++){
            out  << std::hex << std::setw(2)  << std::setfill('0') << int(frame.data[i]);
        }
        out << std::dec << "\n";
        out.flush();
    }
    

    out.close();
    //close socket
    close(s);
    return 0;
}