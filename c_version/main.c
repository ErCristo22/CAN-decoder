#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <net/if.h>
#include <sys/socket.h>
#include <linux/can.h>
#include <linux/can/raw.h>
#include <stdbool.h>
#include <stdint.h>

// decode from CAN bytes to human-readable meaning of the signals for - TURNING / ACCELERATING / DOORS
int s;
static int prevSpeed = 0;
static uint8_t prevDoors = 0x00;
int readMessageData(struct can_frame *frame);
void decodeMessage(struct can_frame frame);

int main(void)
{
    s = socket(PF_CAN, SOCK_RAW, CAN_RAW);
    if (s < 0)
    {
        perror("socket error");
        return 1;
    }

    struct sockaddr_can address = {0};
    address.can_family = AF_CAN;
    address.can_ifindex = if_nametoindex("vcan0");

    bind(s, (struct sockaddr *)&address, sizeof(address));
    struct can_frame frame;

    while (1)
    {
        if (readMessageData(&frame) > 0)
        {
            decodeMessage(frame);
        }
    }
}

// returns the Data Length Code of the frame
int readMessageData(struct can_frame *frame)
{

    if (read(s, frame, sizeof(*frame)) < 0)
    {
        perror("Error while reading the frame");
        return -1;
    }
    return 1;
}

void decodeMessage(struct can_frame frame)
{
    if (frame.can_id == 0x0188)
    {
        // for turning, ID 188 4 bytes - 0x02 for right and 0x01 for left [index 0]
        if (frame.data[0] & 0x02)
            printf("TURNING RIGHT\n");
        if (frame.data[0] & 0x01)
            printf("TURNING LEFT\n");
        return;
    }

    if (frame.can_id == 0x0244)
    {
        int speed = (int)(frame.data[3] * 1.78F + 0.5F);
        if (speed != prevSpeed)
        {
            printf("SPEED: %d MPH\n", speed);
            prevSpeed = speed;
        }
        return;
    }

    if (frame.can_id == 0x019B)
    {
        const char *names[4] = {"FRONT LEFT", "FRONT RIGHT", "REAR LEFT", "REAR RIGHT"};
        if (frame.data[2] != prevDoors)
        {
            for (int i = 0; i < 4; i++)
            {
                if (frame.data[2] & (1 << i))
                    printf("%s DOOR: LOCKED\n", names[i]);
                else
                    printf("%s DOOR: UNLOCKED\n", names[i]);
                prevDoors = frame.data[2];
            }
            printf("\n");
            return;
        }
    }
}