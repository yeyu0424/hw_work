typedef unsigned char uint8_t;
typedef unsigned short uint16_t;
typedef unsigned int uint32_t;

typedef struct Msg {
    uint8_t ucBranch;
    uint16_t usLeaf;
} Msg;

int outofbound_1(void *inMsg, uint32_t msgLenTmp)
{
    if (msgLenTmp < (sizeof(Msg))) {
        return -1;
    }

    Msg *varCont = (Msg *)inMsg;
    uint16_t rspLen = *(uint16_t *)(varCont + 1);  // 应告警

    return 0;
}