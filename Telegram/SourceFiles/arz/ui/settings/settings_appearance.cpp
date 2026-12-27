// This is the source code of ARZGram for Desktop.
//
// We do not and cannot prevent the use of our code,
// but be respectful and credit the original author.
//
// Copyright @Radolyn, 2026
#include "arz/ui/settings/settings_appearance.h"

#include "lang_auto.h"
#include "api/api_news_feed.h"
#include "arz/ui/boxes/font_selector.h"
#include "arz/ui/components/avatar_corners_preview.h"
#include "arz/ui/components/icon_picker.h"
#include "arz/ui/settings/arz_builder.h"
#include "arz/ui/settings/settings_arz_utils.h"
#include "arz/ui/settings/settings_main.h"
#include "arz/arz_settings.h"
#include "arz/arz_ui_settings.h"
#include "inline_bots/bot_attach_web_view.h"
#include "main/main_app_config.h"
#include "main/main_session.h"
#include "settings/settings_builder.h"
#include "settings/settings_common.h"
#include "ui/widgets/labels.h"
#include "ui/wrap/padding_wrap.h"
#include "ui/wrap/vertical_layout.h"
#include "ui/painter.h"
#include "window/window_session_controller.h"

#include "styles/style_arz_icons.h"
#include "styles/style_arz_styles.h"
#include "styles/style_dialogs.h"
#include "styles/style_layers.h"
#include "styles/style_menu_icons.h"
#include "styles/style_settings.h"
#include "styles/style_wallet.h"

namespace Settings {

using namespace Builder;
using namespace ArzBuilder;

namespace {

bool HasDrawerBots(not_null<Window::SessionController*> controller) {
	// todo: maybe iterate through all accounts
	const auto bots = &controller->session().attachWebView();
	for (const auto &bot : bots->attachBots()) {
		if (!bot.inMainMenu || !bot.media) {
			continue;
		}
		return true;
	}
	return false;
}

void BuildAppIcon(SectionBuilder &builder, ArzSectionBuilder &arz) {
	builder.addSubsectionTitle({
		.id = u"arz/appIcon"_q,
		.title = tr::arz_AppIconHeader(),
	});

	builder.add([](const WidgetContext &ctx) -> SectionBuilder::WidgetToAdd {
		return {
			.widget = object_ptr<IconPicker>(ctx.container),
			.margin = st::settingsButtonNoIcon.padding,
		};
	});

#if defined Q_OS_WIN || defined Q_OS_MAC
	builder.addDivider();
	builder.addSkip();
	arz.addSettingToggle({
		.id = u"arz/hideNotificationBadge"_q,
		.title = tr::arz_HideNotificationBadge(),
		.getter = &ArzSettings::hideNotificationBadge,
		.setter = &ArzSettings::setHideNotificationBadge,
	});
	builder.addSkip();
	builder.addDividerText(tr::arz_HideNotificationBadgeDescription());
	builder.addSkip();
#else // Q_OS_WIN || Q_OS_MAC
	builder.addDivider();
	builder.addSkip();
#endif // Q_OS_WIN || Q_OS_MAC
}

void BuildAvatarCorners(SectionBuilder &builder, ArzSectionBuilder &arz) {
	const auto settings = &ArzSettings::getInstance();
	const auto controller = builder.controller();

	const auto mapRadius = [](int val) {
		if (val == 0) {
			return tr::arz_AvatarCornersSquare(tr::now).toUpper();
		} else if (val == ArzUiSettings::kMaxAvatarCorners) {
			return tr::arz_AvatarCornersCircle(tr::now).toUpper();
		}
		return QString::number(val);
	};

	builder.add([=](const WidgetContext &ctx) -> SectionBuilder::WidgetToAdd {
		const auto container = ctx.container;
		auto title = object_ptr<Ui::FlatLabel>(
			container,
			tr::arz_AvatarCorners(),
			st::defaultSubsectionTitle);
		const auto titleRaw = title.data();

		const auto badge = Ui::CreateChild<Ui::PaddingWrap<Ui::FlatLabel>>(
			container,
			object_ptr<Ui::FlatLabel>(
				container,
				settings->avatarCornersValue() | rpl::map(mapRadius),
				st::settingsPremiumNewBadge),
			st::arzBetaBadgePadding);
		badge->show();
		badge->setAttribute(Qt::WA_TransparentForMouseEvents);
		badge->paintRequest() | rpl::on_next([=] {
			auto p = QPainter(badge);
			auto hq = PainterHighQualityEnabler(p);
			p.setPen(Qt::NoPen);
			p.setBrush(st::windowBgActive);
			const auto r = st::arzBetaBadgePadding.left();
			p.drawRoundedRect(badge->rect(), r, r);
		}, badge->lifetime());

		titleRaw->geometryValue() | rpl::on_next([=](QRect geometry) {
			badge->moveToLeft(
				geometry.x()
					+ titleRaw->textMaxWidth()
					+ st::settingsPremiumNewBadgePosition.x(),
				geometry.y()
					+ (geometry.height() - badge->height()) / 2);
		}, badge->lifetime());

		return {
			.widget = std::move(title),
			.margin = st::defaultSubsectionTitlePadding,
		};
	}, [] {
		return SearchEntry{
			.id = u"arz/avatarCorners"_q,
			.title = tr::arz_AvatarCorners(tr::now),
		};
	});

	auto previewRaw = static_cast<AvatarCornersPreview*>(nullptr);
	builder.add([&](const WidgetContext &ctx) -> SectionBuilder::WidgetToAdd {
		auto preview = object_ptr<AvatarCornersPreview>(
			ctx.container,
			controller);
		previewRaw = preview.data();
		const auto vMargin = st::settingsButtonNoIcon.padding
			- st::defaultDialogRow.padding;
		return {
			.widget = std::move(preview),
			.margin = QMargins(0, vMargin.top(), 0, vMargin.bottom()),
		};
	});

	arz.addSlider({
		.id = u"arz/avatarCornersSlider"_q,
		.title = rpl::single(QString()),
		.showTitle = false,
		.steps = ArzUiSettings::kMaxAvatarCorners + 1,
		.current = settings->avatarCorners(),
		.onChanged = [=](int val) {
			ArzSettings::getInstance().setAvatarCorners(val);
			if (previewRaw) {
				previewRaw->update();
			}
		},
		.onFinalChanged = [=](int val) {
			ArzSettings::getInstance().setAvatarCorners(val);
			ShowRestartPrompt(controller);
		},
	});

	arz.addSettingToggle({
		.id = u"arz/singleCornerRadius"_q,
		.title = tr::arz_SingleCornerRadius(),
		.getter = &ArzSettings::singleCornerRadius,
		.setter = &ArzSettings::setSingleCornerRadius,
	});

	builder.addSkip();
	builder.addDividerText(tr::arz_SingleCornerRadiusDescription());
	builder.addSkip();
}

void BuildAppearance(SectionBuilder &builder, ArzSectionBuilder &arz) {
	const auto settings = &ArzSettings::getInstance();

	builder.addSubsectionTitle(tr::arz_CategoryAppearance());

	arz.addSettingToggle({
		.id = u"arz/materialSwitches"_q,
		.altIds = { u"arz/newSwitchStyle"_q },
		.title = tr::arz_MaterialSwitches(),
		.getter = &ArzSettings::materialSwitches,
		.setter = &ArzSettings::setMaterialSwitches,
	});
	arz.addSettingToggle({
		.id = u"arz/disableCustomBackgrounds"_q,
		.altIds = { u"arz/customThemes"_q },
		.title = tr::arz_DisableCustomBackgrounds(),
		.getter = &ArzSettings::disableCustomBackgrounds,
		.setter = &ArzSettings::setDisableCustomBackgrounds,
	});
	arz.addSettingToggle({
		.id = u"arz/hidePremiumStatuses"_q,
		.title = tr::arz_HidePremiumStatuses(),
		.getter = &ArzSettings::hidePremiumStatuses,
		.setter = &ArzSettings::setHidePremiumStatuses,
	});

	const auto controller = builder.controller();
	builder.addButton({
		.id = u"arz/monoFont"_q,
		.title = tr::arz_MonospaceFont(),
		.st = &st::settingsButtonNoIcon,
		.label = rpl::combine(
			settings->monoFontValue(),
			tr::arz_FontDefault()
		) | rpl::map([](const QString &font, const QString &fallback) {
			return font.isEmpty() ? fallback : font;
		}),
		.onClick = [=] {
			ArzUi::FontSelectorBox::Show(
				controller,
				[=](const QString &font) {
					ArzSettings::getInstance().setMonoFont(font);
				});
		},
	});

	arz.addSectionDivider();
}

void BuildChatFolders(SectionBuilder &builder, ArzSectionBuilder &arz) {
	builder.addSubsectionTitle(tr::arz_ChatFoldersHeader());

	arz.addSettingToggle({
		.id = u"arz/hideNotificationCounters"_q,
		.altIds = { u"arz/tabCounter"_q },
		.title = tr::arz_HideNotificationCounters(),
		.getter = &ArzSettings::hideNotificationCounters,
		.setter = &ArzSettings::setHideNotificationCounters,
	});
	arz.addSettingToggle({
		.id = u"arz/hideAllChatsFolder"_q,
		.altIds = { u"arz/hideAllChats"_q },
		.title = tr::arz_HideAllChats(),
		.getter = &ArzSettings::hideAllChatsFolder,
		.setter = &ArzSettings::setHideAllChatsFolder,
	});

	arz.addSectionDivider();
}

void BuildTrayElements(SectionBuilder &builder, ArzSectionBuilder &arz) {
	builder.addSubsectionTitle(tr::arz_TrayElementsHeader());

	arz.addSettingToggle({
		.id = u"arz/showGhostToggleInTray"_q,
		.title = tr::arz_EnableGhostModeTray(),
		.getter = &ArzSettings::showGhostToggleInTray,
		.setter = &ArzSettings::setShowGhostToggleInTray,
	});

#if defined Q_OS_WIN || defined Q_OS_MAC
	arz.addSettingToggle({
		.id = u"arz/showStreamerToggleInTray"_q,
		.title = tr::arz_EnableStreamerModeTray(),
		.getter = &ArzSettings::showStreamerToggleInTray,
		.setter = &ArzSettings::setShowStreamerToggleInTray,
	});
#endif // Q_OS_WIN || Q_OS_MAC

	arz.addSectionDivider();
}

void BuildDrawerElements(SectionBuilder &builder, ArzSectionBuilder &arz) {
	builder.addSubsectionTitle(tr::arz_DrawerElementsHeader());

	arz.addSettingToggle({
		.id = u"arz/showMyProfileInDrawer"_q,
		.title = tr::lng_menu_my_profile(),
		.getter = &ArzSettings::showMyProfileInDrawer,
		.setter = &ArzSettings::setShowMyProfileInDrawer,
		.icon = { &st::menuIconProfile },
	});

	const auto controller = builder.controller();
	if (controller && HasDrawerBots(controller)) {
		arz.addSettingToggle({
			.id = u"arz/showBotsInDrawer"_q,
			.title = tr::lng_filters_type_bots(),
			.getter = &ArzSettings::showBotsInDrawer,
			.setter = &ArzSettings::setShowBotsInDrawer,
			.icon = { &st::menuIconBot },
		});
	}

	arz.addSettingToggle({
		.id = u"arz/showNewGroupInDrawer"_q,
		.title = tr::lng_create_group_title(),
		.getter = &ArzSettings::showNewGroupInDrawer,
		.setter = &ArzSettings::setShowNewGroupInDrawer,
		.icon = { &st::menuIconGroups },
	});
	arz.addSettingToggle({
		.id = u"arz/showNewChannelInDrawer"_q,
		.title = tr::lng_create_channel_title(),
		.getter = &ArzSettings::showNewChannelInDrawer,
		.setter = &ArzSettings::setShowNewChannelInDrawer,
		.icon = { &st::menuIconChannel },
	});
	arz.addSettingToggle({
		.id = u"arz/showContactsInDrawer"_q,
		.title = tr::lng_menu_contacts(),
		.getter = &ArzSettings::showContactsInDrawer,
		.setter = &ArzSettings::setShowContactsInDrawer,
		.icon = { &st::menuIconUserShow },
	});
	arz.addSettingToggle({
		.id = u"arz/showCallsInDrawer"_q,
		.title = tr::lng_menu_calls(),
		.getter = &ArzSettings::showCallsInDrawer,
		.setter = &ArzSettings::setShowCallsInDrawer,
		.icon = { &st::menuIconPhone },
	});
	arz.addSettingToggle({
		.id = u"arz/showSavedMessagesInDrawer"_q,
		.title = tr::lng_saved_messages(),
		.getter = &ArzSettings::showSavedMessagesInDrawer,
		.setter = &ArzSettings::setShowSavedMessagesInDrawer,
		.icon = { &st::menuIconSavedMessages },
	});
	arz.addSettingToggle({
		.id = u"arz/showLReadToggleInDrawer"_q,
		.title = tr::arz_LReadMessages(),
		.getter = &ArzSettings::showLReadToggleInDrawer,
		.setter = &ArzSettings::setShowLReadToggleInDrawer,
		.icon = { &st::arzLReadMenuIcon },
	});
	arz.addSettingToggle({
		.id = u"arz/showSReadToggleInDrawer"_q,
		.title = tr::arz_SReadMessages(),
		.getter = &ArzSettings::showSReadToggleInDrawer,
		.setter = &ArzSettings::setShowSReadToggleInDrawer,
		.icon = { &st::arzSReadMenuIcon },
	});
	if (controller && controller->session().appConfig().walletAvailable()) {
		arz.addSettingToggle({
			.id = u"arz/showMoneyInDrawer"_q,
			.title = tr::lng_wallet_menu(),
			.getter = &ArzSettings::showMoneyInDrawer,
			.setter = &ArzSettings::setShowMoneyInDrawer,
			.icon = { &st::walletMenuIcon },
		});
	}
	if (controller && Api::NewsAvailable(&controller->session())) {
		arz.addSettingToggle({
			.id = u"arz/showNewsInDrawer"_q,
			.title = tr::lng_menu_news(),
			.getter = &ArzSettings::showNewsInDrawer,
			.setter = &ArzSettings::setShowNewsInDrawer,
			.icon = { &st::menuIconNews },
		});
	}
	arz.addSettingToggle({
		.id = u"arz/showNightModeToggleInDrawer"_q,
		.title = tr::lng_menu_night_mode(),
		.getter = &ArzSettings::showNightModeToggleInDrawer,
		.setter = &ArzSettings::setShowNightModeToggleInDrawer,
		.icon = { &st::menuIconNightMode },
	});
	arz.addSettingToggle({
		.id = u"arz/showGhostToggleInDrawer"_q,
		.title = tr::arz_GhostModeToggle(),
		.getter = &ArzSettings::showGhostToggleInDrawer,
		.setter = &ArzSettings::setShowGhostToggleInDrawer,
		.icon = { &st::arzGhostIcon },
	});

#if defined Q_OS_WIN || defined Q_OS_MAC
	arz.addSettingToggle({
		.id = u"arz/showStreamerToggleInDrawer"_q,
		.title = tr::arz_StreamerModeToggle(),
		.getter = &ArzSettings::showStreamerToggleInDrawer,
		.setter = &ArzSettings::setShowStreamerToggleInDrawer,
		.icon = { &st::arzStreamerModeMenuIcon },
	});
#endif // Q_OS_WIN || Q_OS_MAC

	builder.addSkip();
}

const auto kMeta = BuildHelper({
	.id = ArzAppearance::Id(),
	.parentId = ArzMain::Id(),
	.title = &tr::arz_CategoryAppearance,
	.icon = &st::menuIconPalette,
}, [](SectionBuilder &builder) {
	auto arz = ArzSectionBuilder(builder);

	builder.addSkip();
	BuildAppIcon(builder, arz);
	BuildAvatarCorners(builder, arz);
	BuildAppearance(builder, arz);
	BuildChatFolders(builder, arz);
	BuildTrayElements(builder, arz);
	BuildDrawerElements(builder, arz);
	builder.addSkip();
});

} // namespace

rpl::producer<QString> ArzAppearance::title() {
	return tr::arz_CategoryAppearance();
}

ArzAppearance::ArzAppearance(
		QWidget *parent,
		not_null<Window::SessionController*> controller)
: Section(parent, controller) {
	setupContent();
}

void ArzAppearance::setupContent() {
	const auto content = Ui::CreateChild<Ui::VerticalLayout>(this);
	build(content, kMeta.build);
	Ui::ResizeFitChild(this, content);
}

Type ArzAppearanceId() {
	return ArzAppearance::Id();
}

} // namespace Settings
