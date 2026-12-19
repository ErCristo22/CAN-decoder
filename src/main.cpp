#include "decoder.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <cerrno>
#include <cstring>
#include <sys/socket.h>
#include <linux/can.h>
#include <net/if.h>
#include <unistd.h>
#include <algorithm>
#include <cstdint>
#include <vector>

int open_can_socket(const char *ifname);
Frame to_frame(const can_frame &raw);

int main()
{
    auto s = open_can_socket("vcan0");
    if (s < 0)
        return 1;

    can_frame raw;
    std::optional<uint8_t> prevDoors;
    std::optional<uint8_t> prevSpeedRaw;
    std::vector<std::string> names = {"FRONT LEFT", "FRONT RIGHT", "REAR LEFT", "REAR RIGHT"};

    while (read(s, &raw, sizeof(raw)) > 0)
    {

        auto f = to_frame(raw);

        if (auto ts = decode_turn_signals(f))
        {
            if (ts->left)
                std::cout << "TURNING LEFT" << "\n";
            if (ts->right)
                std::cout << "TURNING RIGHT" << "\n";
        }

        if (auto speed = decode_speed_kmh(f))
        {
            if (f.data.at(3) != prevSpeedRaw || !prevSpeedRaw)
            {
                std::cout << "Speed: " << *speed << '\n';
                prevSpeedRaw = f.data.at(3);
            }
        }
        if (auto doors = decode_doors(f))
        {
            std::vector<bool> doorStates = {doors->frontLeft, doors->frontRight, doors->rearLeft, doors->rearRight};
            uint8_t cur = f.data.at(2) & 0x0F;
            uint8_t diff = prevDoors ? (cur ^ *prevDoors) : 0x0F;
            for (int i = 0; i < 4; i++)
            {
                if (diff & (1 << i))
                    std::cout
                        << names.at(i) << " DOOR " << (doorStates.at(i) ? "LOCKED" : "UNLOCKED") << '\n';
            }

            prevDoors = cur;
        }
    }

    close(s);
    return 0;
}

int open_can_socket(const char *ifname)
{
    int s = socket(PF_CAN, SOCK_RAW, CAN_RAW);
    if (s < 0)
    {
        std::cerr << "Error: failed to open socket" << "\n";
        return -1;
    }

    sockaddr_can addr = {};
    addr.can_family = AF_CAN;
    addr.can_ifindex = if_nametoindex(ifname);
    if (addr.can_ifindex == 0)
    {
        std::cerr << "Interface not found\n";
        close(s);
        return -1;
    }

    if (bind(s, (sockaddr *)&addr, sizeof(addr)) < 0)
    {
        perror("Binding error");
        close(s);
        return -2;
    }
    return s;
}

Frame to_frame(const can_frame &raw)
{
    Frame f{};                        // zero-initialize everything
    f.id = raw.can_id & CAN_SFF_MASK; // strip flag bits, keep the 11-bit ID
    f.len = raw.can_dlc;
    if (f.len > 0)
    {
        std::copy(raw.data, raw.data + std::min<uint8_t>(raw.can_dlc, 8), f.data.begin());
    }
    return f;
}
