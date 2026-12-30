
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

D2D1_RECT_F b1TxtRect{ 90.0f, 15.0f, scr_width / 3.0f - 50.0f, 40.0f };
D2D1_RECT_F b2TxtRect{ scr_width / 3.0f + 90.0f, 15.0f, scr_width * 2.0f / 3.0f - 50.0f,  40.0f };
D2D1_RECT_F b3TxtRect{ scr_width * 2.0f / 3.0f + 70.0f, 15.0f, scr_width - 50.0f, 40.0f };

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

bool boss_active{ false };
bool boss_killed = false;

bool need_cave_left{ false };
bool need_cave_right{ false };

wchar_t current_player[16]{ L"TARLYO" };

float scale_x{ 1.0f };
float scale_y{ 1.0f };

float level{ 1.0f };
float distance{ 0 };

int score = 0;

cave::RANDIT RandIt{};

dirs nature_dir{ dirs::stop };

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

		return frame;
	}
};

cave::BAG<EXPLOSION> bExplosions{};

cave::BAG<cave::FIELD*>bFields;

cave::BAG<cave::FIELD*>bObstacles;

cave::FIELD* Intro{ cave::FIELD::create(fields::intro, 0, 0) };

cave::FIELD* Pause{ cave::FIELD::create(fields::pause, 0, 0) };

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
BOOL CheckRecord()
{
	if (score < 1)return no_record;

	int result = 0;
	CheckFile(record_file, &result);
	if (result == FILE_NOT_EXIST)
	{
		std::wofstream rec{ record_file };
		rec << score << std::endl;
		for (int i = 0; i < 16; ++i)rec << static_cast<int>(current_player[i]) << std::endl;
		rec.close();
		return first_record;
	}
	else
	{
		std::wifstream check{ record_file };
		check >> result;
		check.close();
	}

	if (result < score)
	{
		std::wofstream rec{ record_file };
		rec << score << std::endl;
		for (int i = 0; i < 16; ++i)rec << static_cast<int>(current_player[i]) << std::endl;
		rec.close();
		return record;
	}

	return no_record;
}
void GameOver()
{
	KillTimer(bHwnd, bTimer);
	PlaySound(NULL, NULL, NULL);

	switch (CheckRecord())
	{
	case no_record:
		Draw->BeginDraw();
		Draw->DrawBitmap(bmpLoose, FULL_SCREEN);
		Draw->EndDraw();
		if (sound)PlaySound(L".\\res\\snd\\loose.wav", NULL, SND_SYNC);
		else Sleep(4000);
		break;

	case first_record:
		Draw->BeginDraw();
		Draw->DrawBitmap(bmpWin, FULL_SCREEN);
		Draw->EndDraw();
		if (sound)PlaySound(L".\\res\\snd\\win.wav", NULL, SND_SYNC);
		else Sleep(4000);
		break;

	case record:
		Draw->BeginDraw();
		Draw->DrawBitmap(bmpRecord, FULL_SCREEN);
		Draw->EndDraw();
		if (sound)PlaySound(L".\\res\\snd\\record.wav", NULL, SND_SYNC);
		else Sleep(4000);
		break;
	}

	PostQuitMessage(0);
}
void InitGame()
{
	wcscpy_s(current_player, L"TARLYO");

	name_set = false;
	
	level = 1.0f;

	score = 0;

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

	///////////////////////////////////////////////////

	hero_killed = false;
	boss_active = false;
	boss_killed = false;

	need_cave_left = false;
	need_cave_right = false;

	level_skipped = false;

	distance = 0;

	nature_dir = dirs::left;

	bExplosions.clear();

	if (!bFields.empty())
		for (int i = 0; i < bFields.size(); ++i)if (!FreeMem(&bFields[i]))
		{
			LogErr(L"Error releasing bFields container in InitGame() !");
			ErrExit(eWindow);
		}
	bFields.clear();
	for (float i = -scr_width; i < 2.0f * scr_width; i += scr_width)
		bFields.push_back(cave::FIELD::create(static_cast<fields>(RandIt(0, 2)), i, sky));

	if (!bObstacles.empty())
		for (int i = 0; i < bObstacles.size(); ++i)if (!FreeMem(&bObstacles[i]))
		{
			LogErr(L"Error releasing bObstacles container in InitGame() !");
			ErrExit(eWindow);
		}
	bObstacles.clear();

	if (Hero)
	{
		if (!FreeMem(&Hero))
		{
			LogErr(L"Error releasing Hero container in InitGame() !");
			ErrExit(eWindow);
		}
	}
	Hero = cave::HERO::create(RandIt(10.0f, scr_width / 3.0f), RandIt(sky + 10.0f, ground - 100.0f));

	if (!bEvils.empty())
		for (int i = 0; i < bEvils.size(); ++i)if (!FreeMem(&bEvils[i]))
		{
			LogErr(L"Error releasing bEvils container in InitGame() !");
			ErrExit(eWindow);
		}
	bEvils.clear();

	if (!bAssets.empty())
		for (int i = 0; i < bAssets.size(); ++i)delete bAssets[i];
	bAssets.clear();

	if (!bEvilShots.empty())
		for (int i = 0; i < bEvilShots.size(); ++i)if (!FreeMem(&bEvilShots[i]))
		{
			LogErr(L"Error releasing bEvilShots container in InitGame() !");
			ErrExit(eWindow);
		}
	bEvilShots.clear();

	if (!bHeroShots.empty())
		for (int i = 0; i < bHeroShots.size(); ++i)if (!FreeMem(&bHeroShots[i]))
		{
			LogErr(L"Error releasing bHeroShots container in InitGame() !");
			ErrExit(eWindow);
		}
	bHeroShots.clear();
}
void LevelUp()
{
	if (!level_skipped)
	{
		if (sound)mciSendString(L"play .\\res\\snd\\bonus.wav", NULL, NULL, NULL);
		
		int bonus = (int)(level) * 500;
		
		score += bonus;

		for (int i = 0; i <= bonus; i += 10)
		{
			wchar_t txt[50]{ L"БОНУС: " };
			wchar_t add[5]{ L"\0" };
			int size = 0;

			wsprintf(add, L"%d", i);
			wcscat_s(txt, add);
			for (int j = 0; j < 50; ++j)
			{
				if (txt[j] != '\0')++size;
				else break;
			}

			Draw->BeginDraw();
			Draw->DrawBitmap(bmpPause[Pause->get_frame()], Pause->rect);
			if (bigFormat && txtBrush)Draw->DrawTextW(txt, size, bigFormat, D2D1::RectF(250.0f, 100.0f, scr_width, scr_height), 
				txtBrush);
			Draw->EndDraw();
		}
		
	}

	Draw->BeginDraw();
	Draw->DrawBitmap(bmpLevel, FULL_SCREEN);
	Draw->EndDraw();

	++level;

	hero_killed = false;
	boss_active = false;
	boss_killed = false;

	need_cave_left = false;
	need_cave_right = false;

	level_skipped = false;

	distance = 0;

	nature_dir = dirs::left;

	bExplosions.clear();

	if (!bFields.empty())
		for (int i = 0; i < bFields.size(); ++i)if (!FreeMem(&bFields[i]))
		{
			LogErr(L"Error releasing bFields container in InitGame() !");
			ErrExit(eWindow);
		}
	bFields.clear();
	for (float i = -scr_width; i < 2.0f * scr_width; i += scr_width)
		bFields.push_back(cave::FIELD::create(static_cast<fields>(RandIt(0, 2)), i, sky));

	if (!bObstacles.empty())
		for (int i = 0; i < bObstacles.size(); ++i)if (!FreeMem(&bObstacles[i]))
		{
			LogErr(L"Error releasing bObstacles container in InitGame() !");
			ErrExit(eWindow);
		}
	bObstacles.clear();

	if (Hero)
	{
		if (!FreeMem(&Hero))
		{
			LogErr(L"Error releasing Hero container in InitGame() !");
			ErrExit(eWindow);
		}
	}
	Hero = cave::HERO::create(RandIt(10.0f, scr_width / 3.0f), RandIt(sky + 10.0f, ground - 100.0f));

	if (!bEvils.empty())
		for (int i = 0; i < bEvils.size(); ++i)if (!FreeMem(&bEvils[i]))
		{
			LogErr(L"Error releasing bEvils container in InitGame() !");
			ErrExit(eWindow);
		}
	bEvils.clear();

	if (!bAssets.empty())
		for (int i = 0; i < bAssets.size(); ++i)delete bAssets[i];
	bAssets.clear();

	if (!bEvilShots.empty())
		for (int i = 0; i < bEvilShots.size(); ++i)if (!FreeMem(&bEvilShots[i]))
		{
			LogErr(L"Error releasing bEvilShots container in InitGame() !");
			ErrExit(eWindow);
		}
	bEvilShots.clear();

	if (!bHeroShots.empty())
		for (int i = 0; i < bHeroShots.size(); ++i)if (!FreeMem(&bHeroShots[i]))
		{
			LogErr(L"Error releasing bHeroShots container in InitGame() !");
			ErrExit(eWindow);
		}
	bHeroShots.clear();

	if (sound)
	{
		PlaySound(NULL, NULL, NULL);
		PlaySound(L".\\res\\snd\\levelup.wav", NULL, SND_SYNC);
		PlaySound(sound_file, NULL, SND_ASYNC | SND_LOOP);
	}
	else Sleep(4000);
}
void HallofFame()
{
	int result{ 0 };
	CheckFile(record_file, &result);
	if (result == FILE_NOT_EXIST)
	{
		if (sound)mciSendString(L"play .\\res\\snd\\negative.wav", NULL, NULL, NULL);
		MessageBox(bHwnd, L"Все още няма рекорд на играта !\n\nПостарай се повече !",
			L"Липсва файл !", MB_OK | MB_APPLMODAL | MB_ICONEXCLAMATION);
		return;
	}

	wchar_t rec_txt[40]{ L"КАПИТАН: " };
	wchar_t saved_player[16]{ L"\0" };
	wchar_t saved_score[5]{ L"\0" };

	std::wifstream rec{ record_file };
	rec >> result;
	for (int i = 0; i < 16; ++i)
	{
		int letter{ 0 };
		rec >> letter;
		saved_player[i] = static_cast<wchar_t>(letter);
	}
	rec.close();

	wcscat_s(rec_txt, saved_player);
	wsprintf(saved_score, L"%d", result);

	wcscat_s(rec_txt, L"\nСВЕТОВЕН РЕКОРД: ");
	wcscat_s(rec_txt, saved_score);

	result = 0;
	for (int i = 0; i < 40; ++i)
	{
		if (rec_txt[i] != '\0')++result;
		else break;
	}

	Draw->BeginDraw();
	Draw->DrawBitmap(bmpPause[Pause->get_frame()], FULL_SCREEN);
	if (bigFormat && txtBrush)Draw->DrawTextW(rec_txt, result, bigFormat, D2D1::RectF(50.0f, 60.0f, scr_width, scr_height), 
		txtBrush);
	Draw->EndDraw();

	if (sound)mciSendString(L"play .\\res\\snd\\showrec.wav", NULL, NULL, NULL);
	Sleep(4000);
}
void SaveGame()
{
	int result = 0;
	CheckFile(save_file, &result);
	if (result == FILE_EXIST)
	{
		if (sound)mciSendString(L"play .\\res\\snd\\exclamation.wav", NULL, NULL, NULL);
		if (MessageBox(bHwnd, L"Има записана игра !\n\nНаистина ли я презаписваш ?",
			L"Презапис !", MB_YESNO | MB_APPLMODAL | MB_ICONQUESTION) == IDNO)return;
	}
	
	std::wofstream save{ save_file };

	save << hero_killed << std::endl;
	save << level << std::endl;
	save << boss_active << std::endl;
	save << boss_killed << std::endl;
	save << level_skipped << std::endl;
	save << distance << std::endl;
	save << score << std::endl;

	for (int i = 0; i < 16; ++i)save << static_cast<int>(current_player[i]) << std::endl;
	save << name_set << std::endl;

	save << bObstacles.size() << std::endl;
	if (!bObstacles.empty())
	{
		for (size_t i = 0; i < bObstacles.size(); ++i)
		{
			save << static_cast<int>(bObstacles[i]->type) << std::endl;
			save << bObstacles[i]->start.x << std::endl;
			save << bObstacles[i]->start.y << std::endl;
		}
	}

	if (Hero)
	{
		save << Hero->start.x << std::endl;
		save << Hero->start.y << std::endl;
		save << Hero->lifes << std::endl;
		save << Hero->damage << std::endl;
		save << Hero->armor << std::endl;
	}

	save << bEvils.size() << std::endl;
	if (!bEvils.empty())
	{
		for (size_t i = 0; i < bEvils.size(); ++i)
		{
			save << static_cast<int>(bEvils[i]->type) << std::endl;
			save << bEvils[i]->start.x << std::endl;
			save << bEvils[i]->start.y << std::endl;
			save << bEvils[i]->armor << std::endl;
			save << bEvils[i]->damage << std::endl;
			save << bEvils[i]->lifes << std::endl;
		}
	}

	save.close();

	if (sound)mciSendString(L"play .\\res\\snd\\save.wav", NULL, NULL, NULL);

	MessageBox(bHwnd, L"Играта е запазена !", L"Запис !", MB_OK | MB_APPLMODAL | MB_ICONINFORMATION);
}
void LoadGame()
{
	int result = 0;
	CheckFile(save_file, &result);
	if (result == FILE_NOT_EXIST)
	{
		if (sound)mciSendString(L"play .\\res\\snd\\negative.wav", NULL, NULL, NULL);
		MessageBox(bHwnd, L"Все още няма записана игра !\n\nПостарай се повече !",
			L"Липсва файл !", MB_OK | MB_APPLMODAL | MB_ICONEXCLAMATION);
		return;
	}
	else
	{
		if (sound)mciSendString(L"play .\\res\\snd\\exclamation.wav", NULL, NULL, NULL);
		if (MessageBox(bHwnd, L"Прогресът по настоящата игра ще се загуби !\n\nНаистина ли я презаписваш ?",
			L"Презапис !", MB_YESNO | MB_APPLMODAL | MB_ICONQUESTION) == IDNO)return;
	}

	need_cave_left = false;
	need_cave_right = false;

	nature_dir = dirs::left;

	bExplosions.clear();

	if (!bFields.empty())
		for (int i = 0; i < bFields.size(); ++i)if (!FreeMem(&bFields[i]))
		{
			LogErr(L"Error releasing bFields container in LoadGame() !");
			ErrExit(eWindow);
		}
	bFields.clear();
	for (float i = -scr_width; i < 2.0f * scr_width; i += scr_width)
		bFields.push_back(cave::FIELD::create(static_cast<fields>(RandIt(0, 2)), i, sky));

	if (!bObstacles.empty())
		for (int i = 0; i < bObstacles.size(); ++i)if (!FreeMem(&bObstacles[i]))
		{
			LogErr(L"Error releasing bObstacles container in LoadGame() !");
			ErrExit(eWindow);
		}
	bObstacles.clear();

	if (Hero)
	{
		if (!FreeMem(&Hero))
		{
			LogErr(L"Error releasing Hero container in LoadGame() !");
			ErrExit(eWindow);
		}
	}

	if (!bEvils.empty())
		for (int i = 0; i < bEvils.size(); ++i)if (!FreeMem(&bEvils[i]))
		{
			LogErr(L"Error releasing bEvils container in LoadGame() !");
			ErrExit(eWindow);
		}
	bEvils.clear();

	if (!bAssets.empty())
		for (int i = 0; i < bAssets.size(); ++i)delete bAssets[i];
	bAssets.clear();

	if (!bEvilShots.empty())
		for (int i = 0; i < bEvilShots.size(); ++i)if (!FreeMem(&bEvilShots[i]))
		{
			LogErr(L"Error releasing bEvilShots container in LoadGame() !");
			ErrExit(eWindow);
		}
	bEvilShots.clear();

	if (!bHeroShots.empty())
		for (int i = 0; i < bHeroShots.size(); ++i)if (!FreeMem(&bHeroShots[i]))
		{
			LogErr(L"Error releasing bHeroShots container in LoadGame() !");
			ErrExit(eWindow);
		}
	bHeroShots.clear();

//////////////////////////////////////////////////////////////////////////

	std::wifstream save{ save_file };

	save >> hero_killed;
	if (hero_killed)GameOver();
	save >> level;
	save >> boss_active;
	save >> boss_killed;
	save >> level_skipped;
	save >> distance;
	save >> score;

	for (int i = 0; i < 16; ++i)
	{
		int letter{ 0 };
		save >> letter;
		current_player[i] = static_cast<wchar_t>(letter);
	}
	save >> name_set;

	save >> result;
	if (result)
	{
		for (size_t i = 0; i < result; ++i)
		{
			int ttype{ 0 };
			float sx{ 0 };
			float sy{ 0 };

			save >> ttype;
			save >> sx;
			save >> sy;

			bObstacles.push_back(cave::FIELD::create(static_cast<fields>(ttype), sx, sy));
		}
	}

	float hero_sx{ 0 };
	float hero_sy{ 0 };
	int hero_lifes{ 0 };
	int hero_damage{ 0 };
	int hero_armor{ 0 };
	save >> hero_sx;
	save >> hero_sy;
	save >> hero_lifes;
	save >> hero_damage;
	save >> hero_armor;
	Hero = cave::HERO::create(hero_sx, hero_sy);
	Hero->lifes = hero_lifes;
	Hero->damage = hero_damage;
	Hero->armor = hero_armor;

	save >> result;
	if (result)
	{
		for (size_t i = 0; i < result; ++i)
		{
			int ttype{ 0 };
			float tx{ 0 };
			float ty{ 0 };
			int tarmor{ 0 };
			int tdamage{ 0 };
			int tlifes{ 0 };

			save >> ttype;
			save >> tx;
			save >> ty;
			save >> tarmor;
			save >> tdamage;
			save >> tlifes;

			bEvils.push_back(cave::EVIL::create(static_cast<evils>(ttype), tx, ty));
			bEvils.back()->armor = tarmor;
			bEvils.back()->damage = tdamage;
			bEvils.back()->lifes = tlifes;
		}
	}

	save.close();

	if (sound)mciSendString(L"play .\\res\\snd\\save.wav", NULL, NULL, NULL);

	MessageBox(bHwnd, L"Играта е заредена !", L"Зареждане !", MB_OK | MB_APPLMODAL | MB_ICONINFORMATION);
}
void ShowHelp()
{
	int result{ 0 };
	CheckFile(help_file, &result);
	if (result == FILE_NOT_EXIST)
	{
		if (sound)mciSendString(L"play .\\res\\snd\\negative.wav", NULL, NULL, NULL);
		MessageBox(bHwnd, L"Липсва помощна информация за играта !\n\nСвържете се с разработчика !",
			L"Липсва файл !", MB_OK | MB_APPLMODAL | MB_ICONERROR);
		return;
	}

	decode::BAG<wchar_t> rec_txt{};

	decode::Decode(help_file, rec_txt);

	Draw->BeginDraw();

	if (nrmFormat && statBrush && txtBrush && hgltBrush && inactBrush && b1BckgBrush && b2BckgBrush && b3BckgBrush)
	{
		Draw->Clear(D2D1::ColorF(D2D1::ColorF::Purple));

		Draw->FillRectangle(D2D1::RectF(0, 0, scr_width, 50.0f), statBrush);
		Draw->FillRectangle(D2D1::RectF(0, ground, scr_width, scr_height), statBrush);

		Draw->FillRoundedRectangle(D2D1::RoundedRect(b1Rect, 15.0f, 20.0f), b1BckgBrush);
		Draw->FillRoundedRectangle(D2D1::RoundedRect(b2Rect, 15.0f, 20.0f), b2BckgBrush);
		Draw->FillRoundedRectangle(D2D1::RoundedRect(b3Rect, 15.0f, 20.0f), b3BckgBrush);

		if (name_set)Draw->DrawTextW(L"ИМЕ НА ПИЛОТ", 13, nrmFormat, b1TxtRect, inactBrush);
		else
		{
			if (!b1Hglt)Draw->DrawTextW(L"ИМЕ НА ПИЛОТ", 13, nrmFormat, b1TxtRect, txtBrush);
			else Draw->DrawTextW(L"ИМЕ НА ПИЛОТ", 13, nrmFormat, b1TxtRect, hgltBrush);
		}
		if (!b2Hglt)Draw->DrawTextW(L"ЗВУЦИ ON / OFF", 15, nrmFormat, b2TxtRect, txtBrush);
		else Draw->DrawTextW(L"ЗВУЦИ ON / OFF", 15, nrmFormat, b2TxtRect, hgltBrush);
		if (!b3Hglt)Draw->DrawTextW(L"ПОМОЩ ЗА ИГРАТА", 16, nrmFormat, b3TxtRect, txtBrush);
		else Draw->DrawTextW(L"ПОМОЩ ЗА ИГРАТА", 16, nrmFormat, b3TxtRect, hgltBrush);

		Draw->DrawTextW(rec_txt.get_main_ptr(), (UINT32)(rec_txt.size() - 2), midFormat, 
			D2D1::RectF(10.0f, 100.0f, scr_width, scr_height), txtBrush);
	}
	Draw->EndDraw();

	if (sound)mciSendString(L"play .\\res\\snd\\showhelp.wav", NULL, NULL, NULL);
}

INT_PTR CALLBACK DlgProc(HWND hwnd, UINT ReceivedMsg, WPARAM wParam, LPARAM lParam)
{
	switch (ReceivedMsg)
	{
	case WM_INITDIALOG:
		SendMessage(hwnd, WM_SETICON, ICON_BIG, (LPARAM)(bIcon));
		return true;

	case WM_CLOSE:
		EndDialog(hwnd, IDCANCEL);
		break;

	case WM_COMMAND:
		switch (LOWORD(wParam))
		{
		case IDCANCEL:
			EndDialog(hwnd, IDCANCEL);
			break;

		case IDOK:
			if (GetDlgItemTextW(hwnd, IDC_NAME, current_player, 16) < 1)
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
				else wcscpy_s(current_player, L"TARLYO");

				if (sound)mciSendString(L"play .\\res\\snd\\exclamation.wav", NULL, NULL, NULL);
				MessageBox(bHwnd, L"Ха, ха, ха ! Забрави си името !", L"Забраватор !", MB_OK | MB_APPLMODAL | MB_ICONASTERISK);
				
				EndDialog(hwnd, IDCANCEL);
				break;
			}
			EndDialog(hwnd, IDOK);
			break;
		}
		break;
	}

	return (INT_PTR)(FALSE);
}
LRESULT CALLBACK WinProc(HWND hwnd, UINT ReceivedMsg, WPARAM wParam, LPARAM lParam)
{
	switch (ReceivedMsg)
	{
	case WM_CREATE:
		if (SetTimer(hwnd, bTimer, 500, NULL))
		{
			bBar = CreateMenu();
			bMain = CreateMenu();
			bStore = CreateMenu();

			AppendMenu(bBar, MF_POPUP, (UINT_PTR)(bMain), L"Основно меню");
			AppendMenu(bBar, MF_POPUP, (UINT_PTR)(bStore), L"Меню за данни");

			AppendMenu(bMain, MF_STRING, mNew, L"Нова игра");
			AppendMenu(bMain, MF_STRING, mLvl, L"Следващо ниво");
			AppendMenu(bMain, MF_SEPARATOR, NULL, NULL);
			AppendMenu(bMain, MF_STRING, mExit, L"Изход");

			AppendMenu(bStore, MF_STRING, mSave, L"Запази игра");
			AppendMenu(bStore, MF_STRING, mLoad, L"Зареди игра");
			AppendMenu(bStore, MF_SEPARATOR, NULL, NULL);
			AppendMenu(bStore, MF_STRING, mHoF, L"Зала на славата");

			SetMenu(hwnd, bBar);
			InitGame();
		}
		break;

	case WM_CLOSE:
		pause = true;
		if (sound)mciSendString(L"play .\\res\\snd\\exclamation.wav", NULL, NULL, NULL);
		if (MessageBox(hwnd, L"Прогресът по тази игра ще бъде загубен !\n\nНаистина ли излизаш ?",
			L"Изход !", MB_YESNO | MB_APPLMODAL | MB_ICONQUESTION) == IDNO)
		{
			pause = false;
			break;
		}
		GameOver();
		break;

	case WM_TIMER:
		if (pause || !Hero)break;
		else
		{
			if (!boss_active)
			{
				if (nature_dir == dirs::left)distance += 10.0f;
				else if (nature_dir == dirs::right && Hero->center.x <= 200.0f)distance -= 10.0f;
				if (distance < 0)distance = 0;
			}

			if (distance >= 6000 + (int)(level) * 100)
			{
				if (!boss_active)
				{
					boss_active = true;
					bEvils.push_back(cave::EVIL::create(static_cast<evils>(RandIt(3, 4)), scr_width + RandIt(50.0f, 300.0f),
						sky + 270.0f));
				}
				break;
			}
		}
		break;

	case WM_SETCURSOR:
		GetCursorPos(&cur_pos);
		ScreenToClient(hwnd, &cur_pos);
		if (LOWORD(lParam) == HTCLIENT)
		{
			if (!in_client)
			{
				in_client = true;
				pause = false;
			}

			if (cur_pos.y * scale_y <= 50)
			{
				if (cur_pos.x * scale_x >= b1Rect.left && cur_pos.x * scale_x <= b1Rect.right)
				{
					if (!b1Hglt)
					{
						if (sound)mciSendString(L"play .\\res\\snd\\click.wav", NULL, NULL, NULL);
						b1Hglt = true;
						b2Hglt = false;
						b3Hglt = false;
					}
				}
				else if (cur_pos.x * scale_x >= b2Rect.left && cur_pos.x * scale_x <= b2Rect.right)
				{
					if (!b2Hglt)
					{
						if (sound)mciSendString(L"play .\\res\\snd\\click.wav", NULL, NULL, NULL);
						b1Hglt = false;
						b2Hglt = true;
						b3Hglt = false;
					}
				}
				else if (cur_pos.x * scale_x >= b3Rect.left && cur_pos.x * scale_x <= b3Rect.right)
				{
					if (!b3Hglt)
					{
						if (sound)mciSendString(L"play .\\res\\snd\\click.wav", NULL, NULL, NULL);
						b1Hglt = false;
						b2Hglt = false;
						b3Hglt = true;
					}
				}
				else if (b1Hglt || b2Hglt || b3Hglt)
				{
					if (sound)mciSendString(L"play .\\res\\snd\\click.wav", NULL, NULL, NULL);
					b1Hglt = false;
					b2Hglt = false;
					b3Hglt = false;
				}
			
				SetCursor(outCursor);
				return true;
			}
			else
			{
				if (b1Hglt || b2Hglt || b3Hglt)
				{
					if (sound)mciSendString(L"play .\\res\\snd\\click.wav", NULL, NULL, NULL);
					b1Hglt = false;
					b2Hglt = false;
					b3Hglt = false;
				}

				SetCursor(bCursor);

				return true;
			}
		}
		else
		{
			if (in_client)
			{
				in_client = false;
				pause = true;
			}

			if (b1Hglt || b2Hglt || b3Hglt)
			{
				if (sound)mciSendString(L"play .\\res\\snd\\click.wav", NULL, NULL, NULL);
				b1Hglt = false;
				b2Hglt = false;
				b3Hglt = false;
			}

			SetCursor(LoadCursor(NULL, IDC_ARROW));

			return true;
		}
		break;

	case WM_COMMAND:
		switch (LOWORD(wParam))
		{
		case mNew:
			pause = true;
			if (sound)mciSendString(L"play .\\res\\snd\\exclamation.wav", NULL, NULL, NULL);
			if (MessageBox(hwnd, L"Прогресът по тази игра ще бъде загубен !\n\nНаистина ли рестартираш ?",
				L"Рестарт !", MB_YESNO | MB_APPLMODAL | MB_ICONQUESTION) == IDNO)
			{
				pause = false;
				break;
			}
			InitGame();
			break;

		case mLvl:
			pause = true;
			if (sound)mciSendString(L"play .\\res\\snd\\exclamation.wav", NULL, NULL, NULL);
			if (MessageBox(hwnd, L"Бонусът за това ниво ще бъде загубен !\n\nНаистина ли прескачаш ниво ?",
				L"Прескачане !", MB_YESNO | MB_APPLMODAL | MB_ICONQUESTION) == IDNO)
			{
				pause = false;
				break;
			}
			level_skipped = true;
			LevelUp();
			break;

		case mExit:
			SendMessage(hwnd, WM_CLOSE, NULL, NULL);
			break;

		case mSave:
			pause = true;
			SaveGame();
			pause = false;
			break;

		case mLoad:
			pause = true;
			LoadGame();
			pause = false;
			break;

		case mHoF:
			pause = true;
			HallofFame();
			pause = false;
			break;
		}
		break;

	case WM_LBUTTONDOWN:
		if (HIWORD(lParam) * scale_y <= 50)
		{
			if (LOWORD(lParam) * scale_x >= b1Rect.left && LOWORD(lParam) * scale_x <= b1Rect.right)
			{
				if (name_set)
				{
					if (sound)mciSendString(L"play .\\res\\snd\\negative.wav", NULL, NULL, NULL);
					break;
				}

				if (sound)mciSendString(L"play .\\res\\snd\\select.wav", NULL, NULL, NULL);

				if (DialogBox(bIns, MAKEINTRESOURCE(IDD_PLAYER), hwnd, &DlgProc) == IDOK)
				{
					name_set = true;
					std::wofstream config(config_file);
					config << sound << std::endl;
					for (int i = 0; i < 16; ++i)config << static_cast<int>(current_player[i]) << std::endl;
					config.close();
					break;
				}
			}
			else if (LOWORD(lParam) * scale_x >= b2Rect.left && LOWORD(lParam) * scale_x <= b2Rect.right)
			{
				mciSendString(L"play .\\res\\snd\\select.wav", NULL, NULL, NULL);

				if (sound)
				{
					sound = false;
					PlaySound(NULL, NULL, NULL);
					std::wofstream config(config_file);
					config << sound << std::endl;
					for (int i = 0; i < 16; ++i)config << static_cast<int>(current_player[i]) << std::endl;
					config.close();
					break;
				}
				else
				{
					sound = true;
					PlaySound(sound_file, NULL, SND_ASYNC | SND_LOOP);
					std::wofstream config(config_file);
					config << sound << std::endl;
					for (int i = 0; i < 16; ++i)config << static_cast<int>(current_player[i]) << std::endl;
					config.close();
					break;
				}
			}
			else if (LOWORD(lParam) * scale_x >= b3Rect.left && LOWORD(lParam) * scale_x <= b3Rect.right)
			{
				if (!show_help)
				{
					pause = true;
					show_help = true;
					ShowHelp();
					break;
				}
				else
				{
					pause = false;
					show_help = false;
					break;
				}
			}
		}
		else if (Hero)
		{
			bHeroShots.push_back(cave::SHOT::create(Hero->center.x, Hero->center.y, Hero->shoot_target_x,
				Hero->shoot_target_y, Hero->damage));

			if (sound)mciSendString(L"play .\\res\\snd\\shot.wav", NULL, NULL, NULL);
		}
		break;

	case WM_RBUTTONDOWN:
		if (!Hero)break;
		else
		{
			Hero->set_path(LOWORD(lParam)* scale_x, HIWORD(lParam)* scale_y);
			Hero->set_move_angle();
			
			Hero->shoot_distance_x = Hero->get_move_ex() - Hero->center.x;
			Hero->shoot_distance_y = Hero->get_move_ey() - Hero->center.y;

			Hero->shoot_target_x = Hero->get_move_ex();
			Hero->shoot_target_y = Hero->get_move_ey();

			Hero->moving = true;
		}
		break;

	default: return DefWindowProc(hwnd, ReceivedMsg, wParam, lParam);
	}

	return (LRESULT)(FALSE);
}

void CreateResources()
{
	int result = 0;
	CheckFile(Ltmp_file, &result);

	if (result == FILE_EXIST)ErrExit(eStarted);
	else
	{
		std::wofstream start{ Ltmp_file };
		start << L"Game started at: " << std::chrono::system_clock::now();
		start.close();
	}

	int winx = (int)(GetSystemMetrics(SM_CXSCREEN) / 2 - (int)(scr_width / 2.0f));
	int winy = 10;

	if (GetSystemMetrics(SM_CXSCREEN) < winx + (int)(scr_width) ||
		GetSystemMetrics(SM_CYSCREEN) < winy + (int)(scr_height))ErrExit(eScreen);

	bIcon = (HICON)(LoadImage(NULL, L".\\res\\main.ico", IMAGE_ICON, 256, 171, LR_LOADFROMFILE));
	if (!bIcon)ErrExit(eIcon);
	
	bCursor = LoadCursorFromFile(L".\\res\\main.ani");
	outCursor = LoadCursorFromFile(L".\\res\\out.ani");
	if (!bCursor || !outCursor)ErrExit(eCursor);

	bWinClass.lpszClassName = bWinClassName;
	bWinClass.hInstance = bIns;
	bWinClass.lpfnWndProc = &WinProc;
	bWinClass.hbrBackground = CreateSolidBrush(RGB(100, 100, 100));
	bWinClass.hIcon = bIcon;
	bWinClass.hCursor = bCursor;
	bWinClass.style = CS_DROPSHADOW;

	if (!RegisterClass(&bWinClass))ErrExit(eClass);

	bHwnd = CreateWindow(bWinClassName, L"КОСМИЧЕСКИ ПЕЩЕРИ", WS_CAPTION | WS_SYSMENU, winx, winy, (int)(scr_width),
		(int)(scr_height), NULL, NULL, bIns, NULL);
	if (!bHwnd)ErrExit(eWindow);
	else
	{
		ShowWindow(bHwnd, SW_SHOWDEFAULT);

		HRESULT hr = D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &iFactory);
		if (hr != S_OK)
		{
			LogErr(L"Error creating main D2D1Factory !");
			ErrExit(eD2D);
		}

		if (iFactory)
		{
			hr = iFactory->CreateHwndRenderTarget(D2D1::RenderTargetProperties(), D2D1::HwndRenderTargetProperties(bHwnd,
				D2D1::SizeU((UINT32)(scr_width), (UINT32)(scr_height))), &Draw);
			if (hr != S_OK)
			{
				LogErr(L"Error creating main D2D1HwndRenderTarget !");
				ErrExit(eD2D);
			}
		}

		if (Draw)
		{
			RECT DPIRect{};
			GetClientRect(bHwnd, &DPIRect);

			D2D1_SIZE_F DIPRect{ Draw->GetSize() };

			scale_x = DIPRect.width / (DPIRect.right - DPIRect.left);
			scale_y = DIPRect.height / (DPIRect.bottom - DPIRect.top);

			D2D1_GRADIENT_STOP gStops[2]{};
			ID2D1GradientStopCollection* gColl{ nullptr };

			gStops[0].position = 0;
			gStops[0].color = D2D1::ColorF(D2D1::ColorF::DarkGray);
			gStops[1].position = 1.0f;
			gStops[0].color = D2D1::ColorF(D2D1::ColorF::Brown);

			hr = Draw->CreateGradientStopCollection(gStops, 2, &gColl);
			if (hr != S_OK)
			{
				LogErr(L"Error creating D2D1GradientStopCollection !");
				ErrExit(eD2D);
			}

			if (gColl)
			{
				hr = Draw->CreateRadialGradientBrush(D2D1::RadialGradientBrushProperties(D2D1::Point2F(b1Rect.left +
					(b1Rect.right - b1Rect.left) / 2.0f, 25.0f), D2D1::Point2F(0, 0), b1Rect.left +
					(b1Rect.right - b1Rect.left) / 2.0f, 25.0f), gColl, &b1BckgBrush);

				hr = Draw->CreateRadialGradientBrush(D2D1::RadialGradientBrushProperties(D2D1::Point2F(b2Rect.left +
					(b2Rect.right - b2Rect.left) / 2.0f, 25.0f), D2D1::Point2F(0, 0), b2Rect.left +
					(b2Rect.right - b2Rect.left) / 2.0f, 25.0f), gColl, &b2BckgBrush);
			
				hr = Draw->CreateRadialGradientBrush(D2D1::RadialGradientBrushProperties(D2D1::Point2F(b3Rect.left +
					(b3Rect.right - b3Rect.left) / 2.0f, 25.0f), D2D1::Point2F(0, 0), b3Rect.left +
					(b3Rect.right - b3Rect.left) / 2.0f, 25.0f), gColl, &b3BckgBrush);
				if (hr != S_OK)
				{
					LogErr(L"Error creating D2D1RadialGradientBrushes !");
					ErrExit(eD2D);
				}

				if (!FreeMem(&gColl))
				{
					LogErr(L"Error releasing gColl !");
					ErrExit(eD2D);
				}
			}

			hr = Draw->CreateSolidColorBrush(D2D1::ColorF(D2D1::ColorF::Cyan), &statBrush);
			hr = Draw->CreateSolidColorBrush(D2D1::ColorF(D2D1::ColorF::Lime), &txtBrush);
			hr = Draw->CreateSolidColorBrush(D2D1::ColorF(D2D1::ColorF::DarkOrange), &hgltBrush);
			hr = Draw->CreateSolidColorBrush(D2D1::ColorF(D2D1::ColorF::DarkOrchid), &inactBrush);
			if (hr != S_OK)
			{
				LogErr(L"Error creating D2D1SolidColorBrushes !");
				ErrExit(eD2D);
			}

			bmpBullet = Load(L".\\res\\img\\bullet.png", Draw);
			if (!bmpBullet)
			{
				LogErr(L"Error loading bmpBullet !");
				ErrExit(eD2D);
			}
			bmpLogo = Load(L".\\res\\img\\field\\logos\\start.png", Draw);
			if (!bmpLogo)
			{
				LogErr(L"Error loading bmpLogo !");
				ErrExit(eD2D);
			}
			bmpWin = Load(L".\\res\\img\\field\\logos\\win.png", Draw);
			if (!bmpWin)
			{
				LogErr(L"Error loading bmpWin !");
				ErrExit(eD2D);
			}
			bmpLoose = Load(L".\\res\\img\\field\\logos\\loose.png", Draw);
			if (!bmpLoose)
			{
				LogErr(L"Error loading bmpLoose !");
				ErrExit(eD2D);
			}
			bmpRecord = Load(L".\\res\\img\\field\\logos\\record.png", Draw);
			if (!bmpRecord)
			{
				LogErr(L"Error loading bmpRecord !");
				ErrExit(eD2D);
			}
			bmpLevel = Load(L".\\res\\img\\field\\logos\\level.png", Draw);
			if (!bmpLevel)
			{
				LogErr(L"Error loading bmpLevel !");
				ErrExit(eD2D);
			}

			bmpGoldUp = Load(L".\\res\\img\\field\\gold.png", Draw);
			if (!bmpGoldUp)
			{
				LogErr(L"Error loading bmpGoldUp !");
				ErrExit(eD2D);
			}
			bmpGoldDown = Load(L".\\res\\img\\field\\gold_d.png", Draw);
			if (!bmpGoldDown)
			{
				LogErr(L"Error loading bmpGoldDown !");
				ErrExit(eD2D);
			}

			bmpSilverUp = Load(L".\\res\\img\\field\\Silver.png", Draw);
			if (!bmpSilverUp)
			{
				LogErr(L"Error loading bmpSilverUp !");
				ErrExit(eD2D);
			}
			bmpSilverDown = Load(L".\\res\\img\\field\\Silver_d.png", Draw);
			if (!bmpSilverDown)
			{
				LogErr(L"Error loading bmpSilverDown !");
				ErrExit(eD2D);
			}

			bmpArmor = Load(L".\\res\\img\\assets\\armor.png", Draw);
			if (!bmpArmor)
			{
				LogErr(L"Error loading bmpArmor !");
				ErrExit(eD2D);
			}
			bmpLifes = Load(L".\\res\\img\\assets\\life.png", Draw);
			if (!bmpLifes)
			{
				LogErr(L"Error loading bmpLifes !");
				ErrExit(eD2D);
			}
			bmpGun = Load(L".\\res\\img\\assets\\gun.png", Draw);
			if (!bmpGun)
			{
				LogErr(L"Error loading bmpGun !");
				ErrExit(eD2D);
			}
			bmpPoints = Load(L".\\res\\img\\assets\\points.png", Draw);
			if (!bmpPoints)
			{
				LogErr(L"Error loading bmpPoints !");
				ErrExit(eD2D);
			}

			for (int i = 0; i < 18; ++i)
			{
				wchar_t name[200]{ L".\\res\\img\\field\\caves\\1\\" };
				wchar_t add[5]{ L"\0" };

				wsprintf(add, L"%d", i);
				wcscat_s(name, add);
				wcscat_s(name, L".png");

				bmpCave1[i] = Load(name, Draw);
				if (!bmpCave1[i])
				{
					LogErr(L"Error loading bmpCave1 image set !");
					ErrExit(eD2D);
				}
			}
			for (int i = 0; i < 111; ++i)
			{
				wchar_t name[200]{ L".\\res\\img\\field\\caves\\2\\0" };
				wchar_t add[5]{ L"\0" };

				if (i < 10)wcscat_s(name, L"00");
				else if (i < 100)wcscat_s(name, L"0");

				wsprintf(add, L"%d", i);
				wcscat_s(name, add);
				wcscat_s(name, L".png");

				bmpCave2[i] = Load(name, Draw);
				if (!bmpCave2[i])
				{
					LogErr(L"Error loading bmpCave2 image set !");
					ErrExit(eD2D);
				}
			}
			for (int i = 0; i < 29; ++i)
			{
				wchar_t name[200]{ L".\\res\\img\\field\\caves\\3\\" };
				wchar_t add[5]{ L"\0" };

				wsprintf(add, L"%d", i);
				wcscat_s(name, add);
				wcscat_s(name, L".png");

				bmpCave3[i] = Load(name, Draw);
				if (!bmpCave3[i])
				{
					LogErr(L"Error loading bmpCave3 image set !");
					ErrExit(eD2D);
				}
			}

			for (int i = 0; i < 40; ++i)
			{
				wchar_t name[200]{ L".\\res\\img\\field\\intro\\" };
				wchar_t add[5]{ L"\0" };

				wsprintf(add, L"%d", i);
				wcscat_s(name, add);
				wcscat_s(name, L".png");

				bmpIntro[i] = Load(name, Draw);
				if (!bmpIntro[i])
				{
					LogErr(L"Error loading bmpIntro image set !");
					ErrExit(eD2D);
				}
			}
			for (int i = 0; i < 81; ++i)
			{
				wchar_t name[200]{ L".\\res\\img\\field\\pause\\0" };
				wchar_t add[5]{ L"\0" };

				if (i < 10)wcscat_s(name, L"0");
				
				wsprintf(add, L"%d", i);
				wcscat_s(name, add);
				wcscat_s(name, L".png");

				bmpPause[i] = Load(name, Draw);
				if (!bmpPause[i])
				{
					LogErr(L"Error loading bmpPause image set !");
					ErrExit(eD2D);
				}
			}

			for (int i = 0; i < 61; ++i)
			{
				wchar_t name[200]{ L".\\res\\img\\hero\\" };
				wchar_t add[5]{ L"\0" };

				wsprintf(add, L"%d", i);
				wcscat_s(name, add);
				wcscat_s(name, L".png");

				bmpHero[i] = Load(name, Draw);
				if (!bmpHero[i])
				{
					LogErr(L"Error loading bmpHero image set !");
					ErrExit(eD2D);
				}
			}

			for (int i = 0; i < 4; ++i)
			{
				wchar_t name[200]{ L".\\res\\img\\evils\\battlecruiser\\" };
				wchar_t add[5]{ L"\0" };

				wsprintf(add, L"%d", i);
				wcscat_s(name, add);
				wcscat_s(name, L".png");

				bmpCruiser[i] = Load(name, Draw);
				if (!bmpCruiser[i])
				{
					LogErr(L"Error loading bmpCruiser image set !");
					ErrExit(eD2D);
				}
			}
			for (int i = 0; i < 10; ++i)
			{
				wchar_t name[200]{ L".\\res\\img\\evils\\small\\" };
				wchar_t add[5]{ L"\0" };

				wsprintf(add, L"%d", i);
				wcscat_s(name, add);
				wcscat_s(name, L".png");

				bmpSmallFighter[i] = Load(name, Draw);
				if (!bmpSmallFighter[i])
				{
					LogErr(L"Error loading bmpSmallFighter image set !");
					ErrExit(eD2D);
				}
			}
			for (int i = 0; i < 6; ++i)
			{
				wchar_t name[200]{ L".\\res\\img\\evils\\fighter\\" };
				wchar_t add[5]{ L"\0" };

				wsprintf(add, L"%d", i);
				wcscat_s(name, add);
				wcscat_s(name, L".png");

				bmpFighter[i] = Load(name, Draw);
				if (!bmpFighter[i])
				{
					LogErr(L"Error loading bmpFighter image set !");
					ErrExit(eD2D);
				}
			}
			for (int i = 0; i < 6; ++i)
			{
				wchar_t name[200]{ L".\\res\\img\\evils\\boss1\\" };
				wchar_t add[5]{ L"\0" };

				wsprintf(add, L"%d", i);
				wcscat_s(name, add);
				wcscat_s(name, L".png");

				bmpBoss1[i] = Load(name, Draw);
				if (!bmpBoss1[i])
				{
					LogErr(L"Error loading bmpBoss1 image set !");
					ErrExit(eD2D);
				}
			}
			for (int i = 0; i < 2; ++i)
			{
				wchar_t name[200]{ L".\\res\\img\\evils\\boss2\\" };
				wchar_t add[5]{ L"\0" };

				wsprintf(add, L"%d", i);
				wcscat_s(name, add);
				wcscat_s(name, L".png");

				bmpBoss2[i] = Load(name, Draw);
				if (!bmpBoss2[i])
				{
					LogErr(L"Error loading bmpBoss2 image set !");
					ErrExit(eD2D);
				}
			}

			for (int i = 0; i < 24; ++i)
			{
				wchar_t name[200]{ L".\\res\\img\\explosion\\" };
				wchar_t add[5]{ L"\0" };

				wsprintf(add, L"%d", i);
				wcscat_s(name, add);
				wcscat_s(name, L".png");

				bmpExplosion[i] = Load(name, Draw);
				if (!bmpExplosion[i])
				{
					LogErr(L"Error loading bmpExplosion image set !");
					ErrExit(eD2D);
				}
			}
		}

		hr = DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), reinterpret_cast<IUnknown**>
			(&iWriteFactory));
		if (hr != S_OK)
		{
			LogErr(L"Error creating main D2D1WriteFactory !");
			ErrExit(eD2D);
		}
		if (iWriteFactory)
		{
			hr = iWriteFactory->CreateTextFormat(L"GNABRI", NULL, DWRITE_FONT_WEIGHT_BOLD, DWRITE_FONT_STYLE_OBLIQUE,
				DWRITE_FONT_STRETCH_NORMAL, 16.0f, L"", &nrmFormat);
			hr = iWriteFactory->CreateTextFormat(L"GNABRI", NULL, DWRITE_FONT_WEIGHT_BOLD, DWRITE_FONT_STYLE_OBLIQUE,
				DWRITE_FONT_STRETCH_NORMAL, 32.0f, L"", &midFormat);
			hr = iWriteFactory->CreateTextFormat(L"GNABRI", NULL, DWRITE_FONT_WEIGHT_BOLD, DWRITE_FONT_STYLE_OBLIQUE,
				DWRITE_FONT_STRETCH_NORMAL, 72.0f, L"", &bigFormat);
			if (hr != S_OK)
			{
				LogErr(L"Error creating main D2D1WriteFactory text formats!");
				ErrExit(eD2D);
			}
		}

		if (sound)PlaySound(L".\\res\\snd\\intro.wav", NULL, SND_ASYNC);
		for (int i = 0; i < 250; ++i)
		{
			Draw->BeginDraw();
			Draw->DrawBitmap(bmpIntro[Intro->get_frame()], Intro->rect);
			Draw->DrawBitmap(bmpLogo, FULL_SCREEN);
			Draw->EndDraw();
		}
		if (sound)PlaySound(L".\\res\\snd\\boom.wav", NULL, SND_SYNC);
		else Sleep(3000);
	}
}

int APIENTRY wWinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ LPWSTR lpCmdLine, _In_ int nCmdShow)
{
	bIns = hInstance;
	if (!bIns)
	{
		LogErr(L"Error obtaining base hInstance from Windows !");
		ErrExit(eClass);
	}
	
	CreateResources();

	if (sound)PlaySound(sound_file, NULL, SND_ASYNC | SND_LOOP);

	while (bMsg.message != WM_QUIT)
	{
		if ((bRet = PeekMessage(&bMsg, NULL, NULL, NULL, PM_REMOVE)) != 0)
		{
			if (bRet == -1)ErrExit(eMsg);

			TranslateMessage(&bMsg);
			DispatchMessage(&bMsg);
		}

		if (pause)
		{
			if (show_help)continue;
			if (bigFormat && txtBrush)
			{
				Draw->BeginDraw();
				Draw->DrawBitmap(bmpPause[Pause->get_frame()], Pause->rect);
				Draw->DrawTextW(L"ПАУЗА", 6, bigFormat, D2D1::RectF(scr_width / 2.0f - 100.0f, scr_height / 2.0f - 50.f, 
					scr_width, scr_height), txtBrush);
				Draw->EndDraw();
				continue;
			}
		}

	////////////////////////////////////////////////

		if (Hero)
		{
			nature_dir = dirs::left;

			if (Hero->moving)
			{
				Hero->move(level);
				if (Hero->center.x <= 200.0f && Hero->center.x > Hero->get_move_ex())nature_dir = dirs::right;
			}
		}
		
		if (!bHeroShots.empty())
		{
			for (cave::BAG<cave::SHOT*>::iterator shot = bHeroShots.begin(); shot < bHeroShots.end(); ++shot)
			{
				if (!(*shot)->move(level))
				{
					(*shot)->Release();
					bHeroShots.erase(shot);
					break;
				}
			}
		}
		if (!bEvilShots.empty())
		{
			for (cave::BAG<cave::SHOT*>::iterator shot = bEvilShots.begin(); shot < bEvilShots.end(); ++shot)
			{
				if (!(*shot)->move(level))
				{
					(*shot)->Release();
					bEvilShots.erase(shot);
					break;
				}
			}
		}

		if (!bFields.empty())
		{
			for (cave::BAG<cave::FIELD*>::iterator field = bFields.begin(); field < bFields.end(); ++field)
			{
				if (!(*field)->move(level, nature_dir))
				{
					switch (nature_dir)
					{
					case dirs::left:
						need_cave_right = true;
						bFields.erase(0);
						break;

					case dirs::right:
						need_cave_left = true;
						bFields.erase(bFields.size() - 1);
						break;
					}
				}
			}
		}
		if (need_cave_left)
		{
			need_cave_left = false;
			bFields.push_front(cave::FIELD::create(static_cast<fields>(RandIt(0, 2)), bFields.front()->start.x - scr_width, sky));

		}
		if (need_cave_right)
		{
			need_cave_left = false;
			bFields.push_back(cave::FIELD::create(static_cast<fields>(RandIt(0, 2)), bFields.back()->end.x, sky));
		}

		if (bObstacles.size() < 20 + level && RandIt(0, 200) == 66)
		{
			cave::FIELD* dummy{ nullptr };

			fields ttype = static_cast<fields>(RandIt(3, 6));

			if (ttype == fields::gold_stalactyte || ttype == fields::silver_stalactyte)
				dummy = cave::FIELD::create(ttype, scr_width + RandIt(0.0f, 300.0f), sky);
			else if (ttype == fields::gold_stalagmyte)
				dummy = cave::FIELD::create(ttype, scr_width + RandIt(0.0f, 300.0f), ground - 250.0f);
			else if (ttype == fields::silver_stalagmyte)
				dummy = cave::FIELD::create(ttype, scr_width + RandIt(0.0f, 300.0f), ground - 200.0f);

			bool is_ok = true;

			if (!bObstacles.empty())
			{
				for (int i = 0; i < bObstacles.size(); ++i)
				{
					if (cave::Intersect(bObstacles[i]->rect, dummy->rect))
					{
						is_ok = false;
						break;
					}
				}
			}

			if (is_ok)bObstacles.push_back(dummy);
		}

		if (!bObstacles.empty())
		{
			for (cave::BAG<cave::FIELD*>::iterator obstacle = bObstacles.begin(); obstacle < bObstacles.end(); ++obstacle)
			{
				if (!(*obstacle)->move(level, nature_dir))
				{
					(*obstacle)->Release();
					bObstacles.erase(obstacle);
					break;
				}
			}
		}

		if (!bObstacles.empty() && Hero)
		{
			for (int i = 0; i < bObstacles.size(); ++i)
			{
				if (cave::Intersect(bObstacles[i]->rect, Hero->rect))
				{
					bExplosions.push_back(EXPLOSION(Hero->start.x, Hero->start.y));
					Hero->Release();
					Hero = nullptr;
					hero_killed = true;
					if (sound)mciSendString(L"play .\\res\\snd\\explosion.wav", NULL, NULL, NULL);
					break;
				}
			}
		}

		if (bEvils.size() < 5 + level && RandIt(0, 100) == 66)
			bEvils.push_back(cave::EVIL::create(static_cast<evils>(RandIt(0, 2)), scr_width + RandIt(0.0f, 300.0f),
				RandIt(sky, ground - 100.0f)));

		if (!bEvils.empty() && Hero)
		{
			cave::BAG<D2D1_RECT_F> Obstacles(bObstacles.size());
			cave::BAG<D2D1_RECT_F> Assets(bAssets.size());

			if (!bObstacles.empty())
				for (size_t i = 0; i < bObstacles.size(); ++i)Obstacles.push_back(bObstacles[i]->rect);
			if (!bAssets.empty())
				for (size_t i = 0; i < bAssets.size(); ++i)Assets.push_back(bAssets[i]->rect);

			for (cave::BAG<cave::EVIL*>::iterator evil = bEvils.begin(); evil < bEvils.end(); ++evil)
			{
				cave::AINextMove((*evil), Assets, Obstacles, Hero->center);
				
				switch ((*evil)->action)
				{
				case actions::move:
					(*evil)->move(level);
					break;

				case actions::patrol:
					(*evil)->move(level);
					break;

				case actions::attack:
					{
						int adamage = (*evil)->attack();
						if (adamage)bEvilShots.push_back(cave::SHOT::create((*evil)->center.x, (*evil)->center.y,
							(*evil)->get_move_ex(), (*evil)->get_move_ey(), adamage));
					}
					break;
				}
			}
		}

		if (!bEvils.empty() && !bObstacles.empty())
		{
			for (cave::BAG<cave::EVIL*>::iterator evil = bEvils.begin(); evil < bEvils.end(); ++evil)
			{
				bool killed{ false };

				for (cave::BAG<cave::FIELD*>::iterator obstacle = bObstacles.begin(); obstacle < bObstacles.end(); ++obstacle)
				{
					if (cave::Intersect((*evil)->rect, (*obstacle)->rect))
					{
						if (sound)mciSendString(L"play .\\res\\snd\\explosion.wav", NULL, NULL, NULL);
						bExplosions.push_back(EXPLOSION((*evil)->start.x, (*evil)->start.y));
						(*evil)->Release();
						bEvils.erase(evil);
						killed = true;
						break;
					}
				}
				if (killed)break;
			}
		}

		if (!bEvils.empty() && !bHeroShots.empty())
		{
			bool killed = false;

			for (cave::BAG<cave::EVIL*>::iterator evil = bEvils.begin(); evil < bEvils.end(); ++evil)
			{
				for (cave::BAG<cave::SHOT*>::iterator shot = bHeroShots.begin(); shot < bHeroShots.end(); ++shot)
				{
					if (cave::Intersect((*evil)->rect, (*shot)->rect))
					{
						(*evil)->lifes -= ((*shot)->damage - (*evil)->armor);
						if ((*evil)->lifes > 0)
						{
							if (sound)mciSendString(L"play .\\res\\snd\\hit.wav", NULL, NULL, NULL);
							bExplosions.push_back(EXPLOSION((*shot)->center.x, (*shot)->center.y, true));
						}
						else
						{
							score += 5 * (int)(level);
							if ((*evil)->type == evils::boss1 || (*evil)->type == evils::boss2)
							{
								boss_killed = true;
								score += 100;
							}
							bExplosions.push_back(EXPLOSION((*evil)->start.x, (*evil)->start.y));
							if (RandIt(0, 2) == 2)bAssets.push_back(cave::ASSET::create(static_cast<assets>(RandIt(0, 3)),
								(*evil)->center.x, (*evil)->center.y));
							if (sound)mciSendString(L"play .\\res\\snd\\explosion.wav", NULL, NULL, NULL);
							(*evil)->Release();
							bEvils.erase(evil);
							killed = true;
						}
						
						(*shot)->Release();
						bHeroShots.erase(shot);
						break;
					}
				}
				if (killed)break;
			}
		}

		if (!bEvilShots.empty() && Hero)
		{
			for (cave::BAG<cave::SHOT*>::iterator shot = bEvilShots.begin(); shot < bEvilShots.end(); ++shot)
			{
				if (cave::Intersect((*shot)->rect, Hero->rect))
				{
					Hero->lifes -= ((*shot)->damage - Hero->armor);
					if (Hero->lifes > 0)
					{
						if (sound)mciSendString(L"play .\\res\\snd\\hit.wav", NULL, NULL, NULL);
						bExplosions.push_back(EXPLOSION((*shot)->center.x, (*shot)->center.y, true));
					}
					else
					{
						bExplosions.push_back(EXPLOSION(Hero->center.x, Hero->center.y));
						Hero->Release();
						Hero = nullptr;
						hero_killed = true;
						if (sound)mciSendString(L"play .\\res\\snd\\explosion.wav", NULL, NULL, NULL);
					}
					
					(*shot)->Release();
					bEvilShots.erase(shot);

					break;
				}
			}
		}

		if (Hero && !bAssets.empty())
		{
			for (cave::BAG<cave::ASSET*>::iterator asset = bAssets.begin(); asset < bAssets.end(); ++asset)
			{
				if (!(*asset)->is_active())continue;

				if (cave::Intersect((*asset)->rect, Hero->rect))
				{
					switch ((*asset)->type)
					{
					case assets::armor:
						if (sound)mciSendString(L"play .\\res\\snd\\armor.wav", NULL, NULL, NULL);
						Hero->armor++;
						break;

					case assets::gun:
						if (sound)mciSendString(L"play .\\res\\snd\\upgrade.wav", NULL, NULL, NULL);
						++Hero->damage;
						break;

					case assets::points:
						if (sound)mciSendString(L"play .\\res\\snd\\points.wav", NULL, NULL, NULL);
						score += 20 * (int)level;
						break;

					case assets::life:
						if (sound)mciSendString(L"play .\\res\\snd\\lifes.wav", NULL, NULL, NULL);
						if (Hero->lifes + 50 <= 150)Hero->lifes += 50;
						else Hero->lifes = 150;
						break;
					}

					(*asset)->set_inactive();
				}
			}
		}

		if (!bEvils.empty() && !bAssets.empty())
		{
			for (cave::BAG<cave::EVIL*>::iterator evil = bEvils.begin(); evil < bEvils.end(); ++evil)
			{
				for (cave::BAG<cave::ASSET*>::iterator asset = bAssets.begin(); asset < bAssets.end(); ++asset)
				{
					if (!(*asset)->is_active())continue;

					if (cave::Intersect((*evil)->rect, (*asset)->rect))
					{
						switch ((*asset)->type)
						{
						case assets::armor:
							if (sound)mciSendString(L"play .\\res\\snd\\armor.wav", NULL, NULL, NULL);
							(*evil)->armor++;
							break;

						case assets::gun:
							if (sound)mciSendString(L"play .\\res\\snd\\upgrade.wav", NULL, NULL, NULL);
							++(*evil)->damage;
							break;

						case assets::points:
							if (sound)mciSendString(L"play .\\res\\snd\\points.wav", NULL, NULL, NULL);
							break;

						case assets::life:
							if (sound)mciSendString(L"play .\\res\\snd\\lifes.wav", NULL, NULL, NULL);
							if ((*evil)->lifes + 50 <= (*evil)->get_max_lifes())(*evil)->lifes += 50;
							else (*evil)->lifes = (*evil)->get_max_lifes();
							break;
						}

						(*asset)->set_inactive();
					}
				}
			}
		}

	// DRAW THINGS ***********************************

		Draw->BeginDraw();

		if (!bFields.empty())
		{
			for (int i = 0; i < bFields.size(); ++i)
			{
				switch (bFields[i]->type)
				{
				case fields::cave1:
					Draw->DrawBitmap(bmpCave1[bFields[i]->get_frame()], bFields[i]->rect);
					break;

				case fields::cave2:
					Draw->DrawBitmap(bmpCave2[bFields[i]->get_frame()], bFields[i]->rect);
					break;

				case fields::cave3:
					Draw->DrawBitmap(bmpCave3[bFields[i]->get_frame()], bFields[i]->rect);
					break;
				}
			}
		}

		if (Hero && txtBrush && nrmFormat)
		{
			if (Hero->get_move_angle() != 0)Draw->SetTransform(D2D1::Matrix3x2F::Rotation(Hero->get_move_angle(), Hero->center));

			Draw->DrawBitmap(bmpHero[Hero->get_frame()], Hero->rect);

			Draw->DrawLine(D2D1::Point2F(Hero->start.x + 20.0f, Hero->end.y + 8.0f),
				D2D1::Point2F(Hero->start.x + 10.0f + Hero->lifes / 2.0f, Hero->end.y + 8.0f), txtBrush, 5.0f);
			
			int result = 0;
			for (int i = 0; i < 16; ++i)
			{
				if (current_player[i] != 0)++result;
				else break;
			}

			Draw->DrawTextW(current_player, result, nrmFormat, D2D1::RectF(Hero->start.x + 20.0f,
				Hero->start.y - 20.0f, Hero->end.x + 150.0f, Hero->start.y), txtBrush);

			if (Hero->get_move_angle() != 0)Draw->SetTransform(D2D1::Matrix3x2F::Rotation(0, Hero->center));
		}

		if (!bEvils.empty())
		{
			for (int i = 0; i < bEvils.size(); ++i)
			{
				if (bEvils[i]->get_move_angle() != 0)
					Draw->SetTransform(D2D1::Matrix3x2F::Rotation(bEvils[i]->get_move_angle(), bEvils[i]->center));

				int aframe{ bEvils[i]->get_frame() };

				switch (bEvils[i]->type)
				{
				case evils::boss1:
					Draw->DrawBitmap(bmpBoss1[aframe], Resizer(bmpBoss1[aframe], bEvils[i]->start.x, bEvils[i]->start.y));
					break;

				case evils::boss2:
					Draw->DrawBitmap(bmpBoss2[aframe], Resizer(bmpBoss2[aframe], bEvils[i]->start.x, bEvils[i]->start.y));
					break;

				case evils::cruiser:
					Draw->DrawBitmap(bmpCruiser[aframe], Resizer(bmpCruiser[aframe], bEvils[i]->start.x, bEvils[i]->start.y));
					break;

				case evils::small_fighter:
					Draw->DrawBitmap(bmpSmallFighter[aframe], Resizer(bmpSmallFighter[aframe], 
						bEvils[i]->start.x, bEvils[i]->start.y));
					break;

				case evils::fighter:
					Draw->DrawBitmap(bmpFighter[aframe], Resizer(bmpFighter[aframe], bEvils[i]->start.x, bEvils[i]->start.y));
					break;
				}

				if (hgltBrush)
				{
					if (bEvils[i]->type != evils::boss1 && bEvils[i]->type != evils::boss2)
						Draw->DrawLine(D2D1::Point2F(bEvils[i]->start.x + 10.0f, bEvils[i]->start.y + 8.0f),
							D2D1::Point2F(bEvils[i]->start.x + 10.0f + bEvils[i]->lifes / 1.5f, bEvils[i]->start.y + 8.0f),
							hgltBrush, 5.0f);
					else Draw->DrawLine(D2D1::Point2F(bEvils[i]->start.x + 10.0f, bEvils[i]->start.y + 8.0f),
						D2D1::Point2F(bEvils[i]->start.x + 10.0f + bEvils[i]->lifes / 5.0f, bEvils[i]->start.y + 8.0f),
						hgltBrush, 5.0f);
				}

				if (bEvils[i]->get_move_angle() != 0)
					Draw->SetTransform(D2D1::Matrix3x2F::Rotation(0, bEvils[i]->center));
			}
		}

		if (!bHeroShots.empty())
			for (int i = 0; i < bHeroShots.size(); ++i)
				Draw->DrawBitmap(bmpBullet, bHeroShots[i]->rect);
		if (!bEvilShots.empty())
			for (int i = 0; i < bEvilShots.size(); ++i)
				Draw->DrawBitmap(bmpBullet, bEvilShots[i]->rect);

		if (!bExplosions.empty())
		{
			for (int i = 0; i < bExplosions.size(); ++i)
			{
				int aframe = bExplosions[i].get_frame();

				if (aframe < 0)
				{
					bExplosions.erase(i);
					if (hero_killed)
					{
						Draw->EndDraw();
						GameOver();
					}
					break;
				}
				
				Draw->DrawBitmap(bmpExplosion[aframe], bExplosions[i].rect);
			}
		}
		
		if (!bObstacles.empty())
		{
			for (int i = 0; i < bObstacles.size(); ++i)
			{
				switch (bObstacles[i]->type)
				{
				case fields::gold_stalactyte:
					Draw->DrawBitmap(bmpGoldUp, bObstacles[i]->rect);
					break;

				case fields::silver_stalactyte:
					Draw->DrawBitmap(bmpSilverUp, bObstacles[i]->rect);
					break;

				case fields::gold_stalagmyte:
					Draw->DrawBitmap(bmpGoldDown, bObstacles[i]->rect);
					break;

				case fields::silver_stalagmyte:
					Draw->DrawBitmap(bmpSilverDown, bObstacles[i]->rect);
					break;
				}
			}
		}

		if (!bAssets.empty())
		{
			for (int i = 0; i < bAssets.size(); ++i)
			{
				float topacity{ bAssets[i]->get_opacity() };

				if (topacity <= 0)
				{
					bAssets[i]->Release();
					bAssets.erase(i);
					break;
				}

				switch (bAssets[i]->type)
				{
				case assets::armor:
					Draw->DrawBitmap(bmpArmor, bAssets[i]->rect, topacity);
					break;

				case assets::gun:
					Draw->DrawBitmap(bmpGun, bAssets[i]->rect, topacity);
					break;

				case assets::points:
					Draw->DrawBitmap(bmpPoints, bAssets[i]->rect, topacity);
					break;

				case assets::life:
					Draw->DrawBitmap(bmpLifes, bAssets[i]->rect, topacity);
					break;
				}
			}
		}

	//////////////////////////////////////////////////

		if (nrmFormat && statBrush && txtBrush && hgltBrush && inactBrush && b1BckgBrush && b2BckgBrush && b3BckgBrush)
		{
			Draw->FillRectangle(D2D1::RectF(0, 0, scr_width, 50.0f), statBrush);
			Draw->FillRectangle(D2D1::RectF(0, ground, scr_width, scr_height), statBrush);

			Draw->FillRoundedRectangle(D2D1::RoundedRect(b1Rect, 15.0f, 20.0f), b1BckgBrush);
			Draw->FillRoundedRectangle(D2D1::RoundedRect(b2Rect, 15.0f, 20.0f), b2BckgBrush);
			Draw->FillRoundedRectangle(D2D1::RoundedRect(b3Rect, 15.0f, 20.0f), b3BckgBrush);

			if (name_set)Draw->DrawTextW(L"ИМЕ НА ПИЛОТ", 13, nrmFormat, b1TxtRect, inactBrush);
			else
			{
				if (!b1Hglt)Draw->DrawTextW(L"ИМЕ НА ПИЛОТ", 13, nrmFormat, b1TxtRect, txtBrush);
				else Draw->DrawTextW(L"ИМЕ НА ПИЛОТ", 13, nrmFormat, b1TxtRect, hgltBrush);
			}
			if (!b2Hglt)Draw->DrawTextW(L"ЗВУЦИ ON / OFF", 15, nrmFormat, b2TxtRect, txtBrush);
			else Draw->DrawTextW(L"ЗВУЦИ ON / OFF", 15, nrmFormat, b2TxtRect, hgltBrush);
			if (!b3Hglt)Draw->DrawTextW(L"ПОМОЩ ЗА ИГРАТА", 16, nrmFormat, b3TxtRect, txtBrush);
			else Draw->DrawTextW(L"ПОМОЩ ЗА ИГРАТА", 16, nrmFormat, b3TxtRect, hgltBrush);
		}

		// STATUS **********************************

		if (midFormat && txtBrush && hgltBrush && Hero)
		{
			wchar_t dist_txt[150]{ L"\0" };
			wchar_t add[5]{ L"\0" };
			int dist_size{ 0 };

			swprintf_s(dist_txt, 150, L"%.3f км.", distance / 1000.0f);
		
			for (int i = 0; i < 150; ++i)
			{
				if (dist_txt[i] != '\0')++dist_size;
				else break;
			}
		
			Draw->DrawTextW(dist_txt, dist_size, midFormat, D2D1::RectF(scr_width - 200.0f, sky + 20.0f, scr_width,
				sky + 80.0f), txtBrush);

			dist_size = 0;
			wcscpy_s(dist_txt, L"сила: ");

			wsprintf(add, L"%d", Hero->damage);
			wcscat_s(dist_txt, add);

			wcscat_s(dist_txt, L", броня: ");
			wsprintf(add, L"%d", Hero->armor);
			wcscat_s(dist_txt, add);

			wcscat_s(dist_txt, L", ниво: ");
			wsprintf(add, L"%d", (int)(level));
			wcscat_s(dist_txt, add);

			wcscat_s(dist_txt, L", точки: ");
			wsprintf(add, L"%d", score);
			wcscat_s(dist_txt, add);

			for (int i = 0; i < 150; ++i)
			{
				if (dist_txt[i] != '\0')++dist_size;
				else break;
			}

			Draw->DrawTextW(dist_txt, dist_size, midFormat, D2D1::RectF(10.0f, ground + 5.0f, scr_width, scr_height), hgltBrush);
		}

		////////////////////////////////////////////

		Draw->EndDraw();

		if (boss_killed && bExplosions.empty())LevelUp();
	}

	ReleaseResources();

	std::remove(tmp_file);

    return (int) bMsg.wParam;
}