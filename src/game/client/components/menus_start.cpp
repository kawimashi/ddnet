/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you are missing that file, acquire a complete release at teeworlds.com.                */
#include "menus_start.h"

#include <engine/client/updater.h>
#include <engine/font_icons.h>
#include <engine/graphics.h>
#include <engine/keys.h>
#include <engine/serverbrowser.h>
#include <engine/shared/config.h>
#include <engine/textrender.h>

#include <generated/client_data.h>

#include <game/client/gameclient.h>
#include <game/client/ui.h>
#include <game/localization.h>
#include <game/version.h>

#if defined(CONF_PLATFORM_ANDROID)
#include <android/android_main.h>
#endif

static bool DoBrokenButton(CButtonContainer *pButtonContainer, const char *pText, const CUIRect *pRect, CUI *pUi, float FontSize = 22.0f, ETextAlign Align = TEXTALIGN_MC)
{
	const bool Hovered = pUi->MouseHovered(pRect);
	const float Dt = pUi->Client()->RenderFrameTime();
	const float Step = Dt * 8.0f;
	if(Hovered)
		pButtonContainer->m_FadeAmount = minimum(1.0f, pButtonContainer->m_FadeAmount + Step);
	else
		pButtonContainer->m_FadeAmount = maximum(0.0f, pButtonContainer->m_FadeAmount - Step);

	const float Anim = pButtonContainer->m_FadeAmount;
	// Плавное сглаживание (ease-out)
	const float SmoothAnim = 1.0f - (1.0f - Anim) * (1.0f - Anim);

	CUIRect TextRect = *pRect;
	TextRect.x += SmoothAnim * 10.0f;

	SLabelProperties Props;
	Props.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.45f + 0.55f * SmoothAnim));
	pUi->DoLabel(&TextRect, pText, FontSize, Align, Props);

	return pUi->DoButtonLogic(pButtonContainer, false, pRect);
}

void CMenusStart::RenderStartMenu(CUIRect MainView)
{
	// Полностью чёрный фон
	MainView.Draw(ColorRGBA(0.0f, 0.0f, 0.0f, 1.0f), IGraphics::CORNER_NONE, 0.0f);

	// Белое название клиента сверху
	CUIRect TitleRect;
	MainView.HSplitTop(110.0f, &TitleRect, nullptr);
	TitleRect.HSplitTop(45.0f, nullptr, &TitleRect);
	SLabelProperties TitleProps;
	TitleProps.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f));
	Ui()->DoLabel(&TitleRect, "@brokenclient", 36.0f, TEXTALIGN_MC, TitleProps);

	// Подпись в самом низу экрана
	CUIRect FooterRect;
	MainView.HSplitBottom(32.0f, nullptr, &FooterRect);
	SLabelProperties FooterProps;
	FooterProps.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.5f));
	Ui()->DoLabel(&FooterRect, "by kawimashi", 14.0f, TEXTALIGN_MC, FooterProps);

	const float VMargin = MainView.w / 2.0f - 160.0f;
	CUIRect Button;
	int NewPage = -1;

	// Левое дополнительное меню без рамок
	CUIRect ExtMenu;
	MainView.VSplitLeft(30.0f, nullptr, &ExtMenu);
	ExtMenu.VSplitLeft(110.0f, &ExtMenu, nullptr);
	ExtMenu.HSplitBottom(25.0f, &ExtMenu, nullptr);

	ExtMenu.HSplitBottom(22.0f, &ExtMenu, &Button);
	static CButtonContainer s_DiscordButton;
	if(DoBrokenButton(&s_DiscordButton, Localize("Discord"), &Button, Ui(), 14.0f, TEXTALIGN_ML))
	{
		Client()->ViewLink(Localize("https://ddnet.org/discord"));
	}

	ExtMenu.HSplitBottom(4.0f, &ExtMenu, nullptr);
	ExtMenu.HSplitBottom(22.0f, &ExtMenu, &Button);
	static CButtonContainer s_LearnButton;
	if(DoBrokenButton(&s_LearnButton, Localize("Learn"), &Button, Ui(), 14.0f, TEXTALIGN_ML))
	{
		Client()->ViewLink(Localize("https://wiki.ddnet.org/"));
	}

	ExtMenu.HSplitBottom(4.0f, &ExtMenu, nullptr);
	ExtMenu.HSplitBottom(22.0f, &ExtMenu, &Button);
	static CButtonContainer s_TutorialButton;
	if(DoBrokenButton(&s_TutorialButton, Localize("Tutorial"), &Button, Ui(), 14.0f, TEXTALIGN_ML))
	{
		GameClient()->m_Menus.JoinTutorial();
	}

	ExtMenu.HSplitBottom(4.0f, &ExtMenu, nullptr);
	ExtMenu.HSplitBottom(22.0f, &ExtMenu, &Button);
	static CButtonContainer s_WebsiteButton;
	if(DoBrokenButton(&s_WebsiteButton, Localize("Website"), &Button, Ui(), 14.0f, TEXTALIGN_ML))
	{
		Client()->ViewLink("https://ddnet.org/");
	}

	ExtMenu.HSplitBottom(4.0f, &ExtMenu, nullptr);
	ExtMenu.HSplitBottom(22.0f, &ExtMenu, &Button);
	static CButtonContainer s_NewsButton;
	if(DoBrokenButton(&s_NewsButton, Localize("News"), &Button, Ui(), 14.0f, TEXTALIGN_ML) || CheckHotKey(KEY_N))
		NewPage = CMenus::PAGE_NEWS;

	// Центральные кнопки меню без рамок
	CUIRect Menu;
	MainView.VMargin(VMargin, &Menu);
	Menu.HSplitBottom(55.0f, &Menu, nullptr);

	Menu.HSplitBottom(40.0f, &Menu, &Button);
	static CButtonContainer s_QuitButton;
	bool UsedEscape = false;
	if(DoBrokenButton(&s_QuitButton, Localize("Quit"), &Button, Ui(), 22.0f) || (UsedEscape = Ui()->ConsumeHotkey(CUi::HOTKEY_ESCAPE)) || CheckHotKey(KEY_Q))
	{
		if(UsedEscape || GameClient()->Editor()->HasUnsavedData() || (GameClient()->CurrentRaceTime() / 60 >= g_Config.m_ClConfirmQuitTime && g_Config.m_ClConfirmQuitTime >= 0))
		{
			GameClient()->m_Menus.ShowQuitPopup();
		}
		else
		{
			Client()->Quit();
		}
	}

	Menu.HSplitBottom(35.0f, &Menu, nullptr);
	Menu.HSplitBottom(40.0f, &Menu, &Button);
	static CButtonContainer s_SettingsButton;
	if(DoBrokenButton(&s_SettingsButton, Localize("Settings"), &Button, Ui(), 22.0f) || CheckHotKey(KEY_S))
		NewPage = CMenus::PAGE_SETTINGS;

	Menu.HSplitBottom(8.0f, &Menu, nullptr);
	Menu.HSplitBottom(40.0f, &Menu, &Button);
	static CButtonContainer s_LocalServerButton;
	const bool LocalServerRunning = GameClient()->m_LocalServer.IsServerRunning();
	if(LocalServerRunning)
	{
		CUIRect JoinButton, StopButton;
		Button.VSplitLeft(Button.w / 2.0f, &JoinButton, &StopButton);
		if(DoBrokenButton(&s_LocalServerButton, Localize("Join"), &JoinButton, Ui(), 20.0f) || CheckHotKey(KEY_J))
		{
			GameClient()->m_LocalServer.Connect();
		}
		static CButtonContainer s_StopServerButton;
		if(DoBrokenButton(&s_StopServerButton, Localize("Stop server"), &StopButton, Ui(), 20.0f) || CheckHotKey(KEY_R))
		{
			GameClient()->m_LocalServer.KillServer();
		}
	}
	else if(DoBrokenButton(&s_LocalServerButton, Localize("Run server"), &Button, Ui(), 22.0f) || CheckHotKey(KEY_R))
	{
		GameClient()->m_LocalServer.RunServer({});
	}

	Menu.HSplitBottom(8.0f, &Menu, nullptr);
	Menu.HSplitBottom(40.0f, &Menu, &Button);
	static CButtonContainer s_MapEditorButton;
	if(DoBrokenButton(&s_MapEditorButton, Localize("Editor"), &Button, Ui(), 22.0f) || CheckHotKey(KEY_E))
	{
		g_Config.m_ClEditor = 1;
		Input()->MouseModeRelative();
	}

	Menu.HSplitBottom(8.0f, &Menu, nullptr);
	Menu.HSplitBottom(40.0f, &Menu, &Button);
	static CButtonContainer s_DemoButton;
	if(DoBrokenButton(&s_DemoButton, Localize("Demos"), &Button, Ui(), 22.0f) || CheckHotKey(KEY_D))
	{
		NewPage = CMenus::PAGE_DEMOS;
	}

	Menu.HSplitBottom(8.0f, &Menu, nullptr);
	Menu.HSplitBottom(44.0f, &Menu, &Button);
	static CButtonContainer s_PlayButton;
	if(DoBrokenButton(&s_PlayButton, Localize("Play", "Start menu"), &Button, Ui(), 26.0f) || Ui()->ConsumeHotkey(CUi::HOTKEY_ENTER) || CheckHotKey(KEY_P))
	{
		NewPage = g_Config.m_UiPage >= CMenus::PAGE_INTERNET && g_Config.m_UiPage <= CMenus::PAGE_FAVORITE_COMMUNITY_5 ? g_Config.m_UiPage : CMenus::PAGE_INTERNET;
	}

	// Кнопка консоли и версия в правом нижнем углу
	CUIRect CurVersion, ConsoleButton;
	MainView.HSplitBottom(45.0f, nullptr, &CurVersion);
	CurVersion.VSplitRight(40.0f, &CurVersion, nullptr);
	CurVersion.HSplitTop(20.0f, &ConsoleButton, &CurVersion);
	CurVersion.HSplitTop(5.0f, nullptr, &CurVersion);
	ConsoleButton.VSplitRight(40.0f, nullptr, &ConsoleButton);
	SLabelProperties VerProps;
	VerProps.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.4f));
	Ui()->DoLabel(&CurVersion, GAME_RELEASE_VERSION, 14.0f, TEXTALIGN_MR, VerProps);

	static CButtonContainer s_ConsoleButton;
	TextRender()->SetFontPreset(EFontPreset::ICON_FONT);
	TextRender()->SetRenderFlags(ETextRenderFlags::TEXT_RENDER_FLAG_ONLY_ADVANCE_WIDTH | ETextRenderFlags::TEXT_RENDER_FLAG_NO_X_BEARING | ETextRenderFlags::TEXT_RENDER_FLAG_NO_Y_BEARING | ETextRenderFlags::TEXT_RENDER_FLAG_NO_PIXEL_ALIGNMENT | ETextRenderFlags::TEXT_RENDER_FLAG_NO_OVERSIZE);
	if(GameClient()->m_Menus.DoButton_Menu(&s_ConsoleButton, FontIcon::TERMINAL, 0, &ConsoleButton, BUTTONFLAG_LEFT, nullptr, IGraphics::CORNER_ALL, 5.0f, 0.0f, ColorRGBA(0.0f, 0.0f, 0.0f, 0.0f)))
	{
		GameClient()->m_GameConsole.Toggle(CGameConsole::CONSOLETYPE_LOCAL);
	}
	TextRender()->SetRenderFlags(0);
	TextRender()->SetFontPreset(EFontPreset::DEFAULT_FONT);

	if(NewPage != -1)
	{
		GameClient()->m_Menus.SetShowStart(false);
		GameClient()->m_Menus.SetMenuPage(NewPage);
	}
}

bool CMenusStart::CheckHotKey(int Key) const
{
	return !Input()->ShiftIsPressed() && !Input()->ModifierIsPressed() && !Input()->AltIsPressed() && // no modifier
	       Input()->KeyPress(Key) &&
	       !GameClient()->m_GameConsole.IsActive();
}
