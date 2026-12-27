// This is the source code of ARZGram for Desktop.
//
// We do not and cannot prevent the use of our code,
// but be respectful and credit the original author.
//
// Copyright @Radolyn, 2026
#include "arz/ui/settings/settings_general.h"

#include "lang_auto.h"
#include "arz/ui/settings/arz_builder.h"
#include "arz/ui/settings/settings_arz_utils.h"
#include "arz/ui/settings/settings_main.h"
#include "arz/arz_settings.h"
#include "base/platform/base_platform_info.h"
#include "core/application.h"
#include "lang/lang_text_entity.h"
#include "platform/platform_translate_provider.h"
#include "settings/settings_builder.h"
#include "settings/settings_common.h"
#include "ui/boxes/single_choice_box.h"
#include "ui/toast/toast.h"
#include "ui/widgets/buttons.h"
#include "ui/wrap/vertical_layout.h"
#include "window/window_controller.h"
#include "window/window_session_controller.h"

#include "styles/style_menu_icons.h"
#include "styles/style_settings.h"

namespace Settings {

using namespace Builder;
using namespace ArzBuilder;

namespace {

constexpr auto kNativeTranslateAboutDuration = 6 * crl::time(1000);

void BuildTranslator(SectionBuilder &builder, ArzSectionBuilder &arz) {
	builder.addSubsectionTitle(tr::lng_context_translate());

	const auto settings = &ArzSettings::getInstance();

	const auto options = std::vector{
		std::pair(TranslationProvider::Telegram, u"Telegram"_q),
		std::pair(TranslationProvider::Google, u"Google"_q),
		std::pair(TranslationProvider::Yandex, u"Yandex"_q),
		std::pair(TranslationProvider::Microsoft, u"Microsoft"_q),
	};
	const auto nativeAvailable = Platform::IsTranslateProviderAvailable();
	auto availableOptions = options;
	if (nativeAvailable) {
		availableOptions.push_back(std::pair(
			TranslationProvider::Native,
			[] {
				if constexpr (Platform::IsMac()) {
					return u"macOS"_q;
				} else if constexpr (Platform::IsWindows()) {
					return u"Windows"_q;
				} else {
					return u"Linux"_q;
				}
			}()));
	}
	auto optionLabels = std::vector<QString>();
	optionLabels.reserve(availableOptions.size());
	for (const auto &option : availableOptions) {
		optionLabels.push_back(option.second);
	}

	const auto getIndex = [=](TranslationProvider val) {
		const auto i = ranges::find(
			availableOptions,
			val,
			&std::pair<TranslationProvider, QString>::first);
		return (i != end(availableOptions))
			? int(i - begin(availableOptions))
			: 0;
	};

	auto currentVal = ArzSettings::getInstance().translationProviderValue()
		| rpl::map(getIndex)
		| rpl::map([=](int val) { return availableOptions[val].second; });

	const auto controller = builder.controller();
	const auto button = builder.addButton({
		.id = u"arz/translationProvider"_q,
		.title = tr::arz_TranslationProvider(),
		.st = &st::settingsButtonNoIcon,
		.label = std::move(currentVal),
		.onClick = [=] {
			controller->show(Box([=](not_null<Ui::GenericBox*> box) {
				const auto save = [=](int index) {
					const auto option = availableOptions[index].first;
					ArzSettings::getInstance().setTranslationProvider(option);

					if constexpr (Platform::IsMac()) {
						if (option == TranslationProvider::Native) {
							controller->showToast(Ui::Toast::Config{
								.text = tr::lng_translate_settings_use_platform_mac_about(
									tr::now,
									tr::rich),
								.duration = kNativeTranslateAboutDuration,
							});
						}
					}
				};
				SingleChoiceBox(box, {
					.title = tr::arz_TranslationProvider(),
					.options = optionLabels,
					.initialSelection = getIndex(
						settings->translationProvider()),
					.callback = save,
				});
			}));
		},
	});
	if (button) {
		arz.addBetaBadge(button);
	}
}

void BuildShowPeerId(SectionBuilder &builder) {
	const auto settings = &ArzSettings::getInstance();

	const auto options = std::vector{
		tr::arz_SettingsShowID_Hide(tr::now),
		u"Telegram API"_q,
		u"Bot API"_q,
	};

	auto currentVal = ArzSettings::getInstance().showPeerIdValue()
		| rpl::map([=](PeerIdDisplay val) {
			return OptionAt(options, static_cast<int>(val));
		});

	const auto controller = builder.controller();
	builder.addButton({
		.id = u"arz/showPeerId"_q,
		.altIds = { u"arz/showIdAndDc"_q },
		.title = tr::arz_SettingsShowID(),
		.st = &st::settingsButtonNoIcon,
		.label = std::move(currentVal),
		.onClick = [=] {
			controller->show(Box(
				[=](not_null<Ui::GenericBox*> box) {
					const auto save = [=](int index) {
						ArzSettings::getInstance().setShowPeerId(
							static_cast<PeerIdDisplay>(index));
					};
					SingleChoiceBox(box, {
						.title = tr::arz_SettingsShowID(),
						.options = options,
						.initialSelection = static_cast<int>(settings->showPeerId()),
						.callback = save,
					});
				}));
		},
	});
}

void BuildQoLToggles(SectionBuilder &builder, ArzSectionBuilder &arz) {
	const auto settings = &ArzSettings::getInstance();

	BuildTranslator(builder, arz);
	arz.addSectionDivider();

	builder.addSubsectionTitle(tr::arz_CategoryGeneral());

	const auto controller = builder.controller();
	arz.addToggle({
		.id = u"arz/disableStories"_q,
		.altIds = { u"arz/hideStories"_q },
		.title = tr::arz_DisableStories(),
		.getter = [=] { return settings->disableStories(); },
		.setter = [=](bool enabled) {
			ArzSettings::getInstance().setDisableStories(enabled);
			ShowRestartPrompt(controller);
		},
	});

	arz.addSettingToggle({
		.id = u"arz/disableOpenLinkWarning"_q,
		.title = tr::arz_DisableOpenLinkWarning(),
		.getter = &ArzSettings::disableOpenLinkWarning,
		.setter = &ArzSettings::setDisableOpenLinkWarning,
	});

	arz.addCollapsibleToggle({
		.id = u"arz/similarChannels"_q,
		.title = tr::arz_DisableSimilarChannels(),
		.checkboxes = {
			NestedEntry{
				tr::arz_CollapseSimilarChannels(tr::now),
				[] { return ArzSettings::getInstance().collapseSimilarChannels(); },
				[](bool v) { ArzSettings::getInstance().setCollapseSimilarChannels(v); }
			},
			NestedEntry{
				tr::arz_HideSimilarChannelsTab(tr::now),
				[] { return ArzSettings::getInstance().hideSimilarChannels(); },
				[](bool v) { ArzSettings::getInstance().setHideSimilarChannels(v); }
			}
		},
		.toggledWhenAll = true,
	});

	arz.addSettingToggle({
		.id = u"arz/disableNotificationsDelay"_q,
		.title = tr::arz_DisableNotificationsDelay(),
		.getter = &ArzSettings::disableNotificationsDelay,
		.setter = &ArzSettings::setDisableNotificationsDelay,
	});

	arz.addSectionDivider();

	const auto zalgoButton = builder.addButton({
		.id = u"arz/filterZalgo"_q,
		.title = tr::arz_FilterZalgo(),
		.st = &st::settingsButtonNoIcon,
		.toggled = rpl::single(settings->filterZalgo()),
	});
	if (zalgoButton) {
		zalgoButton->toggledValue(
		) | rpl::filter([=](bool enabled) {
			return (enabled != settings->filterZalgo());
		}) | rpl::on_next([=](bool enabled) {
			ArzSettings::getInstance().setFilterZalgo(enabled);
			ShowRestartPrompt(controller);
		}, zalgoButton->lifetime());
		arz.addBetaBadge(zalgoButton);
	}

	arz.addSettingToggle({
		.id = u"arz/improveLinkPreviews"_q,
		.title = tr::arz_ImproveLinkPreviews(),
		.getter = &ArzSettings::improveLinkPreviews,
		.setter = &ArzSettings::setImproveLinkPreviews,
	});
	arz.addCollapsibleToggle({
		.id = u"arz/confirmations"_q,
		.title = tr::arz_ConfirmationsTitle(),
		.checkboxes = {
			NestedEntry{
				tr::arz_StickerConfirmation(tr::now),
				[] { return ArzSettings::getInstance().stickerConfirmation(); },
				[](bool v) { ArzSettings::getInstance().setStickerConfirmation(v); }
			},
			NestedEntry{
				tr::arz_GIFConfirmation(tr::now),
				[] { return ArzSettings::getInstance().gifConfirmation(); },
				[](bool v) { ArzSettings::getInstance().setGifConfirmation(v); }
			},
			NestedEntry{
				tr::arz_VoiceConfirmation(tr::now),
				[] { return ArzSettings::getInstance().voiceConfirmation(); },
				[](bool v) { ArzSettings::getInstance().setVoiceConfirmation(v); }
			},
			NestedEntry{
				tr::arz_RoundConfirmation(tr::now),
				[] { return ArzSettings::getInstance().roundConfirmation(); },
				[](bool v) { ArzSettings::getInstance().setRoundConfirmation(v); }
			}
		},
		.toggledWhenAll = false,
	});
	arz.addSettingToggle({
		.id = u"arz/showMessageSeconds"_q,
		.altIds = { u"arz/formatTimeWithSeconds"_q },
		.title = tr::arz_SettingsShowMessageSeconds(),
		.getter = &ArzSettings::showMessageSeconds,
		.setter = &ArzSettings::setShowMessageSeconds,
	});

	BuildShowPeerId(builder);

	arz.addSectionDivider();

	builder.addSubsectionTitle(rpl::single(u"Webview"_q));

	arz.addSettingToggle({
		.id = u"arz/spoofWebviewAsAndroid"_q,
		.title = tr::arz_SettingsSpoofWebviewAsAndroid(),
		.getter = &ArzSettings::spoofWebviewAsAndroid,
		.setter = &ArzSettings::setSpoofWebviewAsAndroid,
	});

	arz.addCollapsibleToggle({
		.id = u"arz/biggerWindow"_q,
		.title = tr::arz_SettingsBiggerWindow(),
		.checkboxes = {
			NestedEntry{
				tr::arz_SettingsIncreaseWebviewHeight(tr::now),
				[] { return ArzSettings::getInstance().increaseWebviewHeight(); },
				[](bool v) { ArzSettings::getInstance().setIncreaseWebviewHeight(v); }
			},
			NestedEntry{
				tr::arz_SettingsIncreaseWebviewWidth(tr::now),
				[] { return ArzSettings::getInstance().increaseWebviewWidth(); },
				[](bool v) { ArzSettings::getInstance().setIncreaseWebviewWidth(v); }
			}
		},
		.toggledWhenAll = false,
	});
}

const auto kMeta = BuildHelper({
	.id = ArzGeneral::Id(),
	.parentId = ArzMain::Id(),
	.title = &tr::arz_CategoryGeneral,
	.icon = &st::menuIconShowAll,
}, [](SectionBuilder &builder) {
	auto arz = ArzSectionBuilder(builder);

	builder.addSkip();
	BuildQoLToggles(builder, arz);
	builder.addSkip();
});

} // namespace

rpl::producer<QString> ArzGeneral::title() {
	return tr::arz_CategoryGeneral();
}

ArzGeneral::ArzGeneral(
		QWidget *parent,
		not_null<Window::SessionController*> controller)
: Section(parent, controller) {
	setupContent();
}

void ArzGeneral::setupContent() {
	const auto content = Ui::CreateChild<Ui::VerticalLayout>(this);
	build(content, kMeta.build);
	Ui::ResizeFitChild(this, content);
}

Type ArzGeneralId() {
	return ArzGeneral::Id();
}

} // namespace Settings
