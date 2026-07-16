#include "gearLoader/gearLoader_c.h"
#include "baseMod/baseMod_c.h"
#include "gearLoader/ggxxacpr_c.h"
#include "doomkeys.h"
#include "doomgeneric.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>

#define FRAMEBUFFER_SIZE (DOOMGENERIC_RESX*DOOMGENERIC_RESY)+(256*4)+32
#define KEYQUEUE_SIZE 16

static unsigned short s_KeyQueue[KEYQUEUE_SIZE];
static unsigned int s_KeyQueueWriteIndex = 0;
static unsigned int s_KeyQueueReadIndex = 0;

typedef struct UserHookContext {
    const BaseMod_Api* baseModApi;
} UserHookContext;

DWORD LFF_ADDR = 0x00113820;

static const BaseMod_Api* _baseModApi;
static UserHookContext _userCtx;
static BaseMod_HookId _doomTickHookId;
static BaseMod_HookId _doomRenderHookId;
static BaseMod_HookId _doomInputHookId;

bool created = false;
BYTE *base;
unsigned int LFF;
int *spritesAddr;
GGXXACPR_DrawSpriteParams arg;
GGXXACPR_DrawSpriteParams *argp;
unsigned char *frameBuffer[2];
unsigned int frameCnt = 0;
bool singlelog = true;
int periodDebug = 0;
bool rendered = false;


static unsigned char convertToDoomKey(unsigned char key)
{
	switch (key)
	{
	case VK_RETURN:
		key = KEY_ENTER;
		break;
	case VK_ESCAPE:
		key = KEY_ESCAPE;
		break;
	case VK_LEFT:
		key = KEY_LEFTARROW;
		break;
	case VK_RIGHT:
		key = KEY_RIGHTARROW;
		break;
	case VK_UP:
		key = KEY_UPARROW;
		break;
	case VK_DOWN:
		key = KEY_DOWNARROW;
		break;
	case VK_CONTROL:
		key = KEY_FIRE;
		break;
	case VK_SPACE:
		key = KEY_USE;
		break;
	case VK_SHIFT:
		key = KEY_RSHIFT;
		break;
	default:
		key = tolower(key);
		break;
	}

	return key;
}

static void addKeyToQueue(int pressed, unsigned char keyCode)
{
	unsigned char key = convertToDoomKey(keyCode);
	unsigned short keyData = (pressed << 8) | key;

	s_KeyQueue[s_KeyQueueWriteIndex] = keyData;
	s_KeyQueueWriteIndex++;
	s_KeyQueueWriteIndex %= KEYQUEUE_SIZE;
}

void __stdcall inputhook(void *userData, const BaseMod_HookContext* ctx, const BaseMod_PeekMessageInfo* info) {
    UserHookContext* userCtx = (UserHookContext*)userData;
    const BaseMod_Api* api = userCtx->baseModApi;

    int isInGame = api->GameData->IsInGame();
    
    if (isInGame == 0) {
        return;    
    }

    MSG *msg = (MSG*)info->args.lpMsg;
    
    if (info->success && msg != NULL) {
        switch (msg->message) {
            case WM_KEYDOWN:
                addKeyToQueue(1,msg->wParam);
                break;
            case WM_KEYUP:
                addKeyToQueue(0,msg->wParam);
                break;
        }
    }
}

void lff_call() {
	__asm__ (
		".intel_syntax noprefix\n\t"
		"push eax\n\t"
		"mov eax,0x0\n\t"
		"push 0x0\n\t"
		"push [%0]\n\t"
		"call [%1]\n\t"
		"add esp,8\n\t"
		"pop eax\n\t"
		".att_syntax prefix\n\t"
		:
		: "m"(spritesAddr), "m"(LFF)
	);
}

void DG_Init() {
    printf("[GuiltyDoom] DG_Init\n");
    srand(time(NULL));
    LFF = (unsigned int)base+LFF_ADDR;
    frameBuffer[0] = malloc(FRAMEBUFFER_SIZE);
    frameBuffer[1] = malloc(FRAMEBUFFER_SIZE);
    unsigned short header[16] = {
        0x0010,0x0000,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,
        0x0000,0x0020,0x0008,DOOMGENERIC_RESX,DOOMGENERIC_RESY,0x0009,0x0009,0xFFFF,
    };
    unsigned int palette[256] = {0};
    memcpy(frameBuffer[0],header,32);
    memcpy(frameBuffer[0]+32,palette,256*4);
    memset(frameBuffer[0]+1056,0,DOOMGENERIC_RESX*DOOMGENERIC_RESY);
    memcpy(frameBuffer[1],frameBuffer[0],FRAMEBUFFER_SIZE);   

    spritesAddr = (int*)frameBuffer[0];
    int i = 0;
    while (true) {
	    int ptr = spritesAddr[i];
	    if (ptr == 0xFFFFFFFF) {
		    spritesAddr[i] = 0;
		    break;
	    } else {
		    spritesAddr[i] = ptr + (int)spritesAddr;
	    }
	    i++;
    }
    spritesAddr = (int*)frameBuffer[1];
    i = 0;
    while (true) {
	    int ptr = spritesAddr[i];
	    if (ptr == 0xFFFFFFFF) {
		    spritesAddr[i] = 0;
		    break;
	    } else {
		    spritesAddr[i] = ptr + (int)spritesAddr;
	    }
	    i++;
    }
    spritesAddr = (int*)frameBuffer[0];
    memset(s_KeyQueue, 0, KEYQUEUE_SIZE * sizeof(unsigned short));
}

int getColIndex(unsigned int *pal, uint32_t col) {
    for (int i = 0; i < 256; i++) {
        if (pal[i] == col) {
            return i;
        }
    }
    return -1;
}

void debugFB() {
    if (periodDebug % 240 == 0) {
        printf("[GuiltyDoom] frameBuffer:\n");
        for (int i = 0; i < 1056; i++) {
            printf("%02X ", frameBuffer[0][i]);
            if ((i+1) % 16 == 0) {
                printf("\n");
            }
        }
        printf("[GuiltyDoom] pixels:\n");
        for (int j = 0; j < 1024; j++) {
            printf("%02X ", frameBuffer[0][1056+j]);
            if ((j+1) % 16 == 0) {
                printf("\n");
            }
        }
    }
    periodDebug += 1;
    //singlelog = false;
}

uint32_t convCol(uint32_t col) {
    uint32_t red = (col >> 16) & 0xFF;
    uint32_t green = (col >> 8) & 0xFF;
    uint32_t blue = col & 0xFF;
    uint32_t alpha = 0x80; //(col >> 24) & 0xFF;

    uint32_t conv = (alpha << 24) | (blue << 16) | (green << 8) | red;
    return conv;
}

void DG_DrawFrame() {
    //printf("[GuiltyDoom] DG_DrawFrame\n");
    unsigned int palette[256] = {0};
    int palsize = 0;
    for (int i = 0; i < (DOOMGENERIC_RESX*DOOMGENERIC_RESY); i++) {
        uint32_t col = DG_ScreenBuffer[i];
        col = convCol(col);
        int index = getColIndex(palette,col);
        if (index >= 0) {
            int chunk = index % 32;
            if (chunk > 7 && chunk < 16) {
                index += 8;
            } else {
                if (chunk > 15 && chunk < 24) {
                    index -= 8;
                }
            }
            frameBuffer[frameCnt & 1][1056+i] = (unsigned char)index;
        } else {
            palette[palsize] = col;
            frameBuffer[frameCnt & 1][1056+i] = (unsigned char)palsize;
            palsize += 1;
        }
    }
    memcpy(frameBuffer[frameCnt & 1]+32,palette,256*4);
    unsigned short hash[1] = {rand() % 0xFFFF};
    //printf("[GuiltyDoom] hash = %04X\n",hash[0]);
    memcpy(frameBuffer[frameCnt & 1]+30,hash,2);
    //debugFB();
    
    frameCnt += 1;
}

void DG_SleepMs(uint32_t ms) {
    //printf("[GuiltyDoom] DG_SleepMs %d\n", ms);
    Sleep(ms);
}

uint32_t DG_GetTicksMs() {
    return GetTickCount();
}

int DG_GetKey(int* pressed, unsigned char* doomKey) {
    if (s_KeyQueueReadIndex == s_KeyQueueWriteIndex)
	{
		//key queue is empty

		return 0;
	}
	else
	{
		unsigned short keyData = s_KeyQueue[s_KeyQueueReadIndex];
		s_KeyQueueReadIndex++;
		s_KeyQueueReadIndex %= KEYQUEUE_SIZE;

		*pressed = keyData >> 8;
		*doomKey = keyData & 0xFF;

		return 1;
	}
}

void DG_SetWindowTitle(const char *title) {
    printf("[GuiltyDoom] DG_SetWindowTitle %s\n", title);
    char conv[strlen(title)+1];
    for (int i = 0; i < strlen(title); i++) {
        if (islower(title[i])) {
            conv[i] = toupper(title[i]);
        } else {
            conv[i] = title[i];
        }
    }
    conv[strlen(title)] = 0;
    printf("[GuiltyDoom] title = %s\n",conv);
    _baseModApi->NativeFunctions->RenderCockpitFontText(conv,16,16,0,0xFF,1.0f);
}

void __stdcall render(void *userData, const BaseMod_HookContext* ctx, const BaseMod_GameUpdateInfo* info) {
    UserHookContext* userCtx = (UserHookContext*)userData;
    const BaseMod_Api* api = userCtx->baseModApi;

    int isInGame = api->GameData->IsInGame();
    
    if (isInGame == 0 || frameBuffer[0] == NULL || frameBuffer[1] == NULL) {
        return;  
    }

    spritesAddr = (int*)frameBuffer[(frameCnt-1) & 1];
    lff_call(0);
    arg.spriteId = 0;
	arg.x = 0.0;
	arg.y = 440.0;
	arg.z = 0.0;
	arg.alpha = 1.0;
	arg.attribute = 525;
	arg.zm_x = 1.0;
	arg.zm_y = 1.0;
	arg.listType = 1;
	arg.angle = 0;
	arg.u1 = 1.0;
	arg.v1 = 1.0;
	arg.u0 = 0.0;
	arg.v0 = 0.0;
	argp = &arg;
    _baseModApi->NativeFunctions->DrawSprite(argp,0);
}

void __stdcall ticking(void *userData, const BaseMod_HookContext* ctx, const BaseMod_GameUpdateInfo* info) {
    UserHookContext* userCtx = (UserHookContext*)userData;
    const BaseMod_Api* api = userCtx->baseModApi;

    int isInGame = api->GameData->IsInGame();
    
    if (isInGame == 0) {
        return;    
    }
    
    if (created == false) {
        int argc = 1;
        char *argv[argc]; 
        argv[0] = "GGXXACPR_Win.exe";
        doomgeneric_Create(argc,argv);
        created = true;
    }
    
    doomgeneric_Tick();
}

DWORD WINAPI doomLoop(LPVOID arg) {
    int argc = 1;
    char *argv[argc]; 
    argv[0] = "GGXXACPR_Win.exe";
    doomgeneric_Create(argc,argv);

    for (int i = 0; ; i++) {
        if (_baseModApi->GameData->IsInGame() != 0) {
            doomgeneric_Tick();
        }
    }
}

GEARLOADER_EXPORT void GEARLOADER_CALL Init(GearLoaderContext* ctx, GearLoaderApi* api) {
    base = (BYTE *)GetModuleHandle(NULL);

    const void* retApi;
    SemanticVersion retVer;
    int32_t result = api->RetrieveModApi(ctx,BASEMOD_NAME,BASEMOD_API_VERSION,&retApi,&retVer);

    if (result != 0) {
        printf("BaseMod loading failed for GuiltyDoom (X) - result = %d", result);
        return;
    }

    _baseModApi = (const BaseMod_Api*)retApi;
    _userCtx = (UserHookContext){_baseModApi};

    CreateThread(NULL,0,doomLoop,NULL,0,NULL);

    //_doomTickHookId = _baseModApi->Hooks->BeforeGameUpdate(ticking,&_userCtx);
    _doomRenderHookId = _baseModApi->Hooks->AfterGameUpdate(render,&_userCtx);
    _doomInputHookId = _baseModApi->Hooks->AfterPeekMessage(inputhook,&_userCtx);
}


