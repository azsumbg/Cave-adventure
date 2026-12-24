
#include "framework.h"
#include "Cave adventure.h"
#include <chrono>

#include <mmsystem.h>
#include <d2d1.h>
#include <dwrite.h>
#include "cavelib.h"
#include "D2BMPLOADER.h"
#include "ErrH.h"
#include "FCheck.h"
#include "gifresizer.h"
#include "textdecoder.h"

#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "d2d1.lib")
#pragma comment(lib, "dwrite.lib")
#pragma comment(lib, "cavelib.lib")
#pragma comment(lib, "d2bmploader.lib")
#pragma comment(lib, "errh.lib")
#pragma comment(lib, "fcheck.lib")
#pragma comment(lib, "gifresizer.lib")
#pragma comment(lib, "textdecoder.lib")

constexpr wchar_t bWinClassName[]{ L"CaveWars" };
constexpr char tmp_file[]{ ".\\res\\data\\temp.dat" };
constexpr wchar_t Ltmp_file[]{ L".\\res\\data\\temp.dat" };
constexpr wchar_t help_file[]{ L".\\res\\data\\help.dat" };
constexpr wchar_t sound_file[]{ L".\\res\\snd\\main.wav" };
constexpr wchar_t save_file[]{ L".\\res\\data\\save.dat" };
constexpr wchar_t record_file[]{ L".\\res\\data\\record.dat" };
constexpr wchar_t config_file[]{ L".\\res\\data\\config.dat" };

constexpr int mNew{ 1001 };
constexpr int mLvl{ 1002 };
constexpr int mExit{ 1003 };
constexpr int mLoad{ 1004 };
constexpr int mSave{ 1005 };
constexpr int mHoF{ 1006 };

constexpr int no_record{ 2001 };
constexpr int first_record{ 2002 };
constexpr int record{ 2003 };

WNDCLASS bWinClass{};
HINSTANCE bIns{ nullptr };
HICON bIcon{ nullptr };
HCURSOR bCursor{ nullptr };
HCURSOR outCursor{ nullptr };
HMENU bBar{ nullptr };
HMENU bMain{ nullptr };
HMENU bStore{ nullptr };
HWND bHwnd{ nullptr };
MSG bMsg{};
UINT bTimer{ 0 };

BOOL bRet{ 0 };
POINT cur_pos{};

D2D1_RECT_F b1Rect{ 50.0f, 10.0f, scr_width / 3.0f - 50.0f, 40.0f };
D2D1_RECT_F b2Rect{ scr_width / 3.0f + 50.0f, 10.0f, scr_width * 2.0f / 3.0f - 50.0f,  40.0f };
D2D1_RECT_F b3Rect{ scr_width * 2.0f / 3.0f + 50.0f, 10.0f, scr_width - 50.0f, 40.0f };

D2D1_RECT_F b1TxtRect{ 70.0f, 15.0f, scr_width / 3.0f - 50.0f, 40.0f };
D2D1_RECT_F b2TxtRect{ scr_width / 3.0f + 70.0f, 15.0f, scr_width * 2.0f / 3.0f - 50.0f,  40.0f };
D2D1_RECT_F b3TxtRect{ scr_width * 2.0f / 3.0f + 60.0f, 15.0f, scr_width - 50.0f, 40.0f };

bool pause = false;
bool sound = true;
bool show_help = false;
bool in_client = false;
bool b1Hglt = false;
bool b2Hglt = false;
bool b3Hglt = false;
bool name_set = false;
bool level_skipped = false;
bool hero_killed = false;

bool need_cave_left{ false };
bool need_cave_right{ false };

wchar_t current_player[16]{ L"TARLYO" };

float scale_x{ 1.0f };
float scale_y{ 1.0f };

float level{ 1.0f };
float distance{ 0 };

int score = 0;

class EXPLOSION
{
private:
	int frame{ 0 };
	int max_frames{ 23 };
	int frame_delay{ 3 };

public:
	bool is_small{ false };

	D2D1_RECT_F rect{};

	EXPLOSION(float sx, float sy, bool make_small = false)
	{
		rect.left = sx;
		rect.top = sy;

		is_small = make_small;

		if (!is_small)
		{
			rect.right = rect.left + 100.0f;
			rect.bottom = rect.top + 114.0f;
		}
		else
		{
			rect.right = rect.left + 100.0f / 8.0f;
			rect.bottom = rect.top + 114.0f / 8.0f;
		}
	}

	int get_frame()
	{
		--frame_delay;

		if (frame_delay <= 0)
		{
			frame_delay = 3;
			++frame;
			if (frame > 23)frame = -1;
		}
	}
};

cave::BAG<EXPLOSION> bExplosions{};

cave::BAG<cave::FIELD*>bFields;

cave::HERO* Hero{ nullptr };

cave::BAG<cave::EVIL*> bEvils;

cave::BAG<cave::ASSET*>bAssets;

cave::BAG<cave::SHOT*>bHeroShots;

cave::BAG<cave::SHOT*>bEvilShots;

////////////////////////////////////////////////////

ID2D1Factory* iFactory{ nullptr };
ID2D1HwndRenderTarget* Draw{ nullptr };

ID2D1RadialGradientBrush* b1BckgBrush{ nullptr };
ID2D1RadialGradientBrush* b2BckgBrush{ nullptr };
ID2D1RadialGradientBrush* b3BckgBrush{ nullptr };

ID2D1SolidColorBrush* statBrush{ nullptr };
ID2D1SolidColorBrush* txtBrush{ nullptr };
ID2D1SolidColorBrush* inactBrush{ nullptr };
ID2D1SolidColorBrush* hgltBrush{ nullptr };

IDWriteFactory* iWriteFactory{ nullptr };
IDWriteTextFormat* nrmFormat{ nullptr };
IDWriteTextFormat* midFormat{ nullptr };
IDWriteTextFormat* bigFormat{ nullptr };

ID2D1Bitmap* bmpBullet{ nullptr };

ID2D1Bitmap* bmpLogo{ nullptr };
ID2D1Bitmap* bmpLevel{ nullptr };
ID2D1Bitmap* bmpWin{ nullptr };
ID2D1Bitmap* bmpLoose{ nullptr };
ID2D1Bitmap* bmpRecord{ nullptr };

ID2D1Bitmap* bmpGoldUp{ nullptr };
ID2D1Bitmap* bmpGoldDown{ nullptr };

ID2D1Bitmap* bmpSilverUp{ nullptr };
ID2D1Bitmap* bmpSilverDown{ nullptr };

ID2D1Bitmap* bmpArmor{ nullptr };
ID2D1Bitmap* bmpLifes{ nullptr };
ID2D1Bitmap* bmpGun{ nullptr };
ID2D1Bitmap* bmpPoints{ nullptr };

ID2D1Bitmap* bmpCave1[18]{ nullptr };
ID2D1Bitmap* bmpCave2[111]{ nullptr };
ID2D1Bitmap* bmpCave3[29]{ nullptr };

ID2D1Bitmap* bmpIntro[40]{ nullptr };
ID2D1Bitmap* bmpPause[81]{ nullptr };

ID2D1Bitmap* bmpHero[61]{ nullptr };

ID2D1Bitmap* bmpCruiser[4]{ nullptr };
ID2D1Bitmap* bmpSmallFighter[10]{ nullptr };
ID2D1Bitmap* bmpFighter[6]{ nullptr };
ID2D1Bitmap* bmpBoss1[6]{ nullptr };
ID2D1Bitmap* bmpBoss2[2]{ nullptr };

ID2D1Bitmap* bmpExplosion[24]{ nullptr };

////////////////////////////////////////////////////////////

template<typename T>concept HasRelease = requires(T check)
{
	check.Release();
};
template<HasRelease T>bool FreeMem(T** var)
{
	if ((*var))
	{
		(*var)->Release();
		(*var) = nullptr;
		return true;
	}

	return false;
};
void LogErr(const wchar_t* what)
{
	std::wofstream err{ L".\\res\\data\\error.log", std::ios::app };
	err << what << L" Timestamp of the error:" << std::chrono::system_clock::now() << std::endl;
	err.close();
}
void ReleaseResources()
{
	if (!FreeMem(&iFactory))LogErr(L"Error releasing main D2D1Factory !");
	if (!FreeMem(&Draw))LogErr(L"Error releasing main D2D1HwndRenderTarget !");

	if (!FreeMem(&b1BckgBrush))LogErr(L"Error releasing main b1BckgBrush !");
	if (!FreeMem(&b2BckgBrush))LogErr(L"Error releasing main b2BckgBrush !");
	if (!FreeMem(&b3BckgBrush))LogErr(L"Error releasing main b3BckgBrush !");

	if (!FreeMem(&statBrush))LogErr(L"Error releasing main statBrush !");
	if (!FreeMem(&txtBrush))LogErr(L"Error releasing main txtBrush !");
	if (!FreeMem(&hgltBrush))LogErr(L"Error releasing main hgltBrush !");
	if (!FreeMem(&inactBrush))LogErr(L"Error releasing main inactBrush !");

	if (!FreeMem(&iWriteFactory))LogErr(L"Error releasing main D2D1WriteFactory !");
	if (!FreeMem(&nrmFormat))LogErr(L"Error releasing main nrmFormat !");
	if (!FreeMem(&midFormat))LogErr(L"Error releasing main midFormat !");
	if (!FreeMem(&bigFormat))LogErr(L"Error releasing main bigFormat !");

	if (!FreeMem(&bmpBullet))LogErr(L"Error releasing main bmpBullet !");
	if (!FreeMem(&bmpLogo))LogErr(L"Error releasing main bmpLogo !");
	if (!FreeMem(&bmpLevel))LogErr(L"Error releasing main bmpLevel !");
	if (!FreeMem(&bmpWin))LogErr(L"Error releasing main bmpWin !");
	if (!FreeMem(&bmpLoose))LogErr(L"Error releasing main bmpLoose !");
	if (!FreeMem(&bmpRecord))LogErr(L"Error releasing main bmpRecord !");

	if (!FreeMem(&bmpGoldUp))LogErr(L"Error releasing main bmpGoldUp !");
	if (!FreeMem(&bmpGoldDown))LogErr(L"Error releasing main bmpGoldDown !");
	if (!FreeMem(&bmpSilverUp))LogErr(L"Error releasing main bmpSilverUp !");
	if (!FreeMem(&bmpSilverDown))LogErr(L"Error releasing main bmpSilverDown !");

	if (!FreeMem(&bmpArmor))LogErr(L"Error releasing main bmpArmor !");
	if (!FreeMem(&bmpLifes))LogErr(L"Error releasing main bmpLifes !");
	if (!FreeMem(&bmpGun))LogErr(L"Error releasing main bmpGun !");
	if (!FreeMem(&bmpPoints))LogErr(L"Error releasing main bmpPoints !");

	for (int i = 0; i < 18; ++i)if (!FreeMem(&bmpCave1[i]))LogErr(L"Error releasing main bmpCave1 image set !");
	for (int i = 0; i < 111; ++i)if (!FreeMem(&bmpCave2[i]))LogErr(L"Error releasing main bmpCave2 image set !");
	for (int i = 0; i < 29; ++i)if (!FreeMem(&bmpCave3[i]))LogErr(L"Error releasing main bmpCave3 image set !");

	for (int i = 0; i < 40; ++i)if (!FreeMem(&bmpIntro[i]))LogErr(L"Error releasing main bmpIntro image set !");
	for (int i = 0; i < 81; ++i)if (!FreeMem(&bmpPause[i]))LogErr(L"Error releasing main bmpPause image set !");

	for (int i = 0; i < 61; ++i)if (!FreeMem(&bmpHero[i]))LogErr(L"Error releasing main bmpHero image set !");

	for (int i = 0; i < 4; ++i)if (!FreeMem(&bmpCruiser[i]))LogErr(L"Error releasing main bmpCruiser image set !");
	for (int i = 0; i < 10; ++i)if (!FreeMem(&bmpSmallFighter[i]))LogErr(L"Error releasing main bmpSmallFighter image set !");
	for (int i = 0; i < 6; ++i)if (!FreeMem(&bmpFighter[i]))LogErr(L"Error releasing main bmpFighter image set !");
	for (int i = 0; i < 6; ++i)if (!FreeMem(&bmpBoss1[i]))LogErr(L"Error releasing main bmpBoss1 image set !");
	for (int i = 0; i < 2; ++i)if (!FreeMem(&bmpBoss2[i]))LogErr(L"Error releasing main bmpBoss2 image set !");

	for (int i = 0; i < 24; ++i)if (!FreeMem(&bmpExplosion[i]))LogErr(L"Error releasing main bmpExplosion image set !");
}
void ErrExit(int what)
{
	MessageBeep(MB_ICONERROR);
	MessageBox(NULL, ErrHandle(what), L"Критична грешка !", MB_OK | MB_APPLMODAL | MB_ICONERROR);

	ReleaseResources();

	std::remove(tmp_file);
	exit(1);
}




int APIENTRY wWinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ LPWSTR lpCmdLine, _In_ int nCmdShow)
{
	bIns = hInstance;
	if (!bIns)
	{
		LogErr(L"Error obtaining base hInstance from Windows !");
		ErrExit(eClass);
	}
	else
	{
		int result{ 0 };

		CheckFile(config_file, &result);

		if (result == FILE_EXIST)
		{
			std::wifstream config(config_file);
			
			config >> sound;
		
			for (int i = 0; i < 16; ++i)
			{
				int letter{ 0 };
				config >> letter;
				current_player[i] = static_cast<wchar_t>(letter);
			}

			config.close();
		}
	}










	ReleaseResources();

	std::remove(tmp_file);

    return (int) bMsg.wParam;
}