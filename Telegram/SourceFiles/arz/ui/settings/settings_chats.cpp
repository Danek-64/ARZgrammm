// This is the source code of ARZGram for Desktop.
//
// We do not and cannot prevent the use of our code,
// but be respectful and credit the original author.
//
// Copyright @Radolyn, 2026
#include "arz/ui/settings/settings_chats.h"

#include "lang_auto.h"
#include "arz/ui/boxes/edit_mark_box.h"
#include "arz/ui/components/message_preview.h"
#include "arz/ui/settings/arz_builder.h"
#include "arz/ui/settings/settings_arz_utils.h"
#include "arz/ui/settings/settings_main.h"
#include "arz/arz_settings.h"
#include "settings/settings_builder.h"
#include "settings/settings_common.h"
#include "ui/wrap/vertical_layout.h"
#include "window/window_session_controller.h"

#include "styles/style_arz_icons.h"
#include "styles/style_menu_icons.h"
#include "styles/style_settings.h"

#include <memory>

namespace Settings {

using namespace Builder;
using namespace ArzBuilder;

namespace {

struct PreviewState {
	MessagePreview *widget = nullptr;
};

using ContextMenuSetter = void (ArzSettings::*)(ContextMenuVisibility);

[[nodiscard]] Fn<void(int)> SetContextMenuVisibility(
		ContextMenuSetter setter) {
	return [=](int index) {
		(ArzSettings::getInstance().*setter)(
			static_cast<ContextMenuVisibility>(index));
	};
}

void BuildStickersAndEmoji(SectionBuilder &builder, ArzSectionBuilder &arz) {
	builder.addSubsectionTitle(tr::lng_settings_stickers_emoji());

	arz.addSettingToggle({
		.id = u"arz/showOnlyAddedEmojisAndStickers"_q,
		.title = tr::arz_ShowOnlyAddedEmojisAndStickers(),
		.getter = &ArzSettings::showOnlyAddedEmojisAndStickers,
		.setter = &ArzSettings::setShowOnlyAddedEmojisAndStickers,
	});

	arz.addSettingToggle({
		.id = u"arz/unlimitedRecentStickers"_q,
		.altIds = { u"arz/recentStickersCount"_q },
		.title = tr::arz_SettingsUnlimitedRecentStickers(),
		.getter = &ArzSettings::unlimitedRecentStickers,
		.setter = &ArzSettings::setUnlimitedRecentStickers,
	});

	arz.addCollapsibleToggle({
		.id = u"arz/hideReactions"_q,
		.title = tr::arz_HideReactions(),
		.checkboxes = {
			NestedEntry{
				tr::arz_HideReactionsInChannels(tr::now),
				[] { return !ArzSettings::getInstance().showChannelReactions(); },
				[](bool v) { ArzSettings::getInstance().setShowChannelReactions(!v); }
			},
			NestedEntry{
				tr::arz_HideReactionsInGroups(tr::now),
				[] { return !ArzSettings::getInstance().showGroupReactions(); },
				[](bool v) { ArzSettings::getInstance().setShowGroupReactions(!v); }
			},
			NestedEntry{
				tr::arz_HideReactionsInPrivateChats(tr::now),
				[] { return !ArzSettings::getInstance().showPrivateChatReactions(); },
				[](bool v) { ArzSettings::getInstance().setShowPrivateChatReactions(!v); }
			}
		},
		.toggledWhenAll = false,
	});

	arz.addSectionDivider();
}

void BuildGroupsAndChannels(SectionBuilder &builder, ArzSectionBuilder &arz) {
	const auto settings = &ArzSettings::getInstance();

	builder.addSubsectionTitle(tr::lng_premium_double_limits_subtitle_channels());

	static constexpr auto kBottomButtons = std::array{
		ChannelBottomButton::Hidden,
		ChannelBottomButton::AddToNews,
		ChannelBottomButton::MuteUnmute,
		ChannelBottomButton::DiscussWithFallback,
	};
	const auto bottomButton = ranges::find(
		kBottomButtons,
		settings->channelBottomButton());
	arz.addChooseButton({
		.id = u"arz/channelBottomButton"_q,
		.altIds = { u"arz/bottomButton"_q },
		.title = tr::arz_ChannelBottomButton(),
		.boxTitle = tr::arz_ChannelBottomButton(),
		.initialSelection = int(bottomButton - kBottomButtons.begin()),
		.options = {
			tr::arz_ChannelBottomButtonHide(tr::now),
			tr::lng_channel_add_to_news(tr::now),
			tr::arz_ChannelBottomButtonMute(tr::now),
			tr::arz_ChannelBottomButtonDiscuss(tr::now),
		},
		.setter = [](int index) {
			ArzSettings::getInstance().setChannelBottomButton(
				kBottomButtons[index]);
		},
	});

	arz.addSettingToggle({
		.id = u"arz/quickAdminShortcuts"_q,
		.title = tr::arz_QuickAdminShortcuts(),
		.getter = &ArzSettings::quickAdminShortcuts,
		.setter = &ArzSettings::setQuickAdminShortcuts,
	});
	arz.addSettingToggle({
		.id = u"arz/disableGreetingSticker"_q,
		.title = tr::arz_DisableGreetingSticker(),
		.getter = &ArzSettings::disableGreetingSticker,
		.setter = &ArzSettings::setDisableGreetingSticker,
	});
	arz.addSettingToggle({
		.id = u"arz/autoRunWidgets"_q,
		.title = tr::arz_AutoRunWidgets(),
		.getter = &ArzSettings::autoRunWidgets,
		.setter = &ArzSettings::setAutoRunWidgets,
	});
	arz.addSettingToggle({
		.id = u"arz/showMessageShot"_q,
		.title = tr::arz_SettingsShowMessageShot(),
		.getter = &ArzSettings::showMessageShot,
		.setter = &ArzSettings::setShowMessageShot,
	});

	builder.addSkip();
	builder.addDividerText(tr::arz_SettingsShowMessageShotDescription());
	builder.addSkip();
}

void BuildMarks(
		SectionBuilder &builder,
		ArzSectionBuilder &arz,
		std::shared_ptr<PreviewState> previewState) {
	const auto settings = &ArzSettings::getInstance();
	const auto controller = builder.controller();

	builder.addSubsectionTitle(tr::lng_settings_messages());

	builder.add([=](const WidgetContext &ctx) -> SectionBuilder::WidgetToAdd {
		auto preview = object_ptr<MessagePreview>(ctx.container, controller);
		previewState->widget = preview.data();
		return {
			.widget = std::move(preview),
			.margin = style::margins(
				0,
				st::defaultVerticalListSkip,
				0,
				st::settingsPrivacySkipTop),
		};
	});

	arz.addSettingToggle({
		.id = u"arz/replaceBottomInfoWithIcons"_q,
		.altIds = { u"arz/replaceEditedWithIcon"_q },
		.title = tr::arz_ReplaceMarksWithIcons(),
		.getter = &ArzSettings::replaceBottomInfoWithIcons,
		.setter = &ArzSettings::setReplaceBottomInfoWithIcons,
	});

	builder.scope([&] {
		builder.addButton({
			.id = u"arz/deletedMark"_q,
			.title = tr::arz_DeletedMarkText(),
			.st = &st::settingsButtonNoIcon,
			.label = ArzSettings::getInstance().deletedMarkValue(),
			.onClick = [=] {
				controller->show(Box<EditMarkBox>(
					tr::arz_DeletedMarkText(),
					settings->deletedMark(),
					u"🧹"_q,
					[=](const QString &value) {
						ArzSettings::getInstance().setDeletedMark(value);
					}));
			},
		});

		builder.addButton({
			.id = u"arz/editedMark"_q,
			.title = tr::arz_EditedMarkText(),
			.st = &st::settingsButtonNoIcon,
			.label = ArzSettings::getInstance().editedMarkValue(),
			.onClick = [=] {
				controller->show(Box<EditMarkBox>(
					tr::arz_EditedMarkText(),
					settings->editedMark(),
					tr::lng_edited(tr::now),
					[=](const QString &value) {
						ArzSettings::getInstance().setEditedMark(value);
					}));
			},
		});
	}, ArzSettings::getInstance().replaceBottomInfoWithIconsValue()
		| rpl::map([](bool v) { return !v; }));

	arz.addSettingToggle({
		.id = u"arz/removeMessageTail"_q,
		.title = tr::arz_RemoveMessageTail(),
		.getter = &ArzSettings::removeMessageTail,
		.setter = &ArzSettings::setRemoveMessageTail,
	});
	arz.addSettingToggle({
		.id = u"arz/showForwardsCount"_q,
		.title = tr::arz_ShowForwardsCount(),
		.getter = &ArzSettings::showForwardsCount,
		.setter = &ArzSettings::setShowForwardsCount,
	});

	arz.addSettingToggle({
		.id = u"arz/hideFastShare"_q,
		.altIds = { u"arz/hideShareButton"_q },
		.title = tr::arz_HideShareButton(),
		.getter = &ArzSettings::hideFastShare,
		.setter = &ArzSettings::setHideFastShare,
	});
	arz.addSettingToggle({
		.id = u"arz/simpleQuotesAndReplies"_q,
		.altIds = { u"arz/disableColorfulReplies"_q, u"arz/replyElements"_q },
		.title = tr::arz_SimpleQuotesAndReplies(),
		.getter = &ArzSettings::simpleQuotesAndReplies,
		.setter = &ArzSettings::setSimpleQuotesAndReplies,
	});

	const auto semiTransparent = arz.addSettingToggle({
		.id = u"arz/semiTransparentDeletedMessages"_q,
		.altIds = { u"arz/translucentDeletedMessages"_q },
		.title = tr::arz_SemiTransparentDeletedMessages(),
		.getter = &ArzSettings::semiTransparentDeletedMessages,
		.setter = &ArzSettings::setSemiTransparentDeletedMessages,
	});
	if (semiTransparent) {
		arz.addBetaBadge(semiTransparent);
	}

	arz.addSectionDivider();
}

void BuildWideMessagesMultiplier(
		SectionBuilder &builder,
		ArzSectionBuilder &arz,
		std::shared_ptr<PreviewState> previewState) {
	const auto settings = &ArzSettings::getInstance();

	constexpr auto kMinSize = 1.00;
	constexpr auto kStep = 0.05;

	const auto valueToIndex = [=](double value) {
		return static_cast<int>(std::round((value - kMinSize) / kStep));
	};

	const auto controller = builder.controller();
	arz.addSlider({
		.id = u"arz/messageBubbleRadius"_q,
		.title = tr::arz_MessageBubbleRadius(),
		.steps = 17,
		.current = settings->messageBubbleRadius(),
		.indexToValue = [](int index) { return index; },
		.onChanged = [=](int index) {
			if (previewState->widget) {
				previewState->widget->setBubbleRadius(index);
			}
		},
		.onFinalChanged = [=](int index) {
			if (previewState->widget) {
				previewState->widget->setBubbleRadius(index);
			}
			ArzSettings::getInstance().setMessageBubbleRadius(index);
			ShowRestartPrompt(controller);
		},
		.formatLabel = [](int index) {
			return QString::number(index);
		},
	});

	arz.addSectionDivider();

	arz.addSlider({
		.id = u"arz/wideMultiplier"_q,
		.title = tr::arz_SettingsWideMultiplier(),
		.steps = 61, // (4.00 - 1.00) / 0.05 + 1
		.current = valueToIndex(settings->wideMultiplier()),
		.indexToValue = [](int index) { return index; },
		.onChanged = nullptr,
		.onFinalChanged = [=](int index) {
			ArzSettings::getInstance().setWideMultiplier(
				kMinSize + index * kStep);
			ShowRestartPrompt(controller);
		},
		.formatLabel = [=](int index) {
			return QString::number(kMinSize + index * kStep, 'f', 2);
		},
	});

	builder.addSkip();
	builder.addDividerText(tr::arz_SettingsWideMultiplierDescription());
	builder.addSkip();
}

void BuildContextMenuElements(SectionBuilder &builder, ArzSectionBuilder &arz) {
	const auto settings = &ArzSettings::getInstance();

	builder.addSubsectionTitle(tr::arz_ContextMenuElementsHeader());

	const auto options = std::vector{
		tr::arz_SettingsContextMenuItemHidden(tr::now),
		tr::arz_SettingsContextMenuItemShown(tr::now),
		tr::arz_SettingsContextMenuItemExtended(tr::now),
	};

	arz.addChooseButton({
		.id = u"arz/showReactionsPanelInContextMenu"_q,
		.title = tr::arz_SettingsContextMenuReactionsPanel(),
		.boxTitle = tr::arz_SettingsContextMenuTitle(),
		.initialSelection = static_cast<int>(settings->showReactionsPanelInContextMenu()),
		.options = options,
		.setter = SetContextMenuVisibility(
			&ArzSettings::setShowReactionsPanelInContextMenu),
		.icon = { &st::menuIconReactions },
	});
	arz.addChooseButton({
		.id = u"arz/showViewsPanelInContextMenu"_q,
		.title = tr::arz_SettingsContextMenuViewsPanel(),
		.boxTitle = tr::arz_SettingsContextMenuTitle(),
		.initialSelection = static_cast<int>(settings->showViewsPanelInContextMenu()),
		.options = options,
		.setter = SetContextMenuVisibility(
			&ArzSettings::setShowViewsPanelInContextMenu),
		.icon = { &st::menuIconShowInChat },
	});
	arz.addChooseButton({
		.id = u"arz/showHideMessageInContextMenu"_q,
		.title = tr::arz_ContextHideMessage(),
		.boxTitle = tr::arz_SettingsContextMenuTitle(),
		.initialSelection = static_cast<int>(settings->showHideMessageInContextMenu()),
		.options = options,
		.setter = SetContextMenuVisibility(
			&ArzSettings::setShowHideMessageInContextMenu),
		.icon = { &st::menuIconClear },
	});
	arz.addChooseButton({
		.id = u"arz/showUserMessagesInContextMenu"_q,
		.title = tr::arz_UserMessagesMenuText(),
		.boxTitle = tr::arz_SettingsContextMenuTitle(),
		.initialSelection = static_cast<int>(settings->showUserMessagesInContextMenu()),
		.options = options,
		.setter = SetContextMenuVisibility(
			&ArzSettings::setShowUserMessagesInContextMenu),
		.icon = { &st::menuIconTTL },
	});
	arz.addChooseButton({
		.id = u"arz/showMessageDetailsInContextMenu"_q,
		.title = tr::arz_MessageDetailsPC(),
		.boxTitle = tr::arz_SettingsContextMenuTitle(),
		.initialSelection = static_cast<int>(settings->showMessageDetailsInContextMenu()),
		.options = options,
		.setter = SetContextMenuVisibility(
			&ArzSettings::setShowMessageDetailsInContextMenu),
		.icon = { &st::menuIconInfo },
	});
	arz.addChooseButton({
		.id = u"arz/showRepeatMessageInContextMenu"_q,
		.title = tr::arz_RepeatMessage(),
		.boxTitle = tr::arz_SettingsContextMenuTitle(),
		.initialSelection = static_cast<int>(settings->showRepeatMessageInContextMenu()),
		.options = options,
		.setter = SetContextMenuVisibility(
			&ArzSettings::setShowRepeatMessageInContextMenu),
		.icon = { &st::arzRepeatMenuIcon },
	});
	if (settings->filtersEnabled()) {
		arz.addChooseButton({
			.id = u"arz/showAddFilterInContextMenu"_q,
			.title = tr::arz_RegexFilterQuickAdd(),
			.boxTitle = tr::arz_SettingsContextMenuTitle(),
			.initialSelection = static_cast<int>(settings->showAddFilterInContextMenu()),
			.options = options,
			.setter = SetContextMenuVisibility(
				&ArzSettings::setShowAddFilterInContextMenu),
			.icon = { &st::menuIconAddToFolder },
		});
	}

	builder.addSkip();
	builder.addDividerText(tr::arz_SettingsContextMenuDescription());
	builder.addSkip();
}

void BuildMessageFieldElements(SectionBuilder &builder, ArzSectionBuilder &arz) {
	builder.addSubsectionTitle(tr::arz_MessageFieldElementsHeader());

	arz.addSettingToggle({
		.id = u"arz/showAttachButtonInMessageField"_q,
		.title = tr::arz_MessageFieldElementAttach(),
		.getter = &ArzSettings::showAttachButtonInMessageField,
		.setter = &ArzSettings::setShowAttachButtonInMessageField,
		.icon = { &st::messageFieldAttachIcon },
	});
	arz.addSettingToggle({
		.id = u"arz/showCommandsButtonInMessageField"_q,
		.title = tr::arz_MessageFieldElementCommands(),
		.getter = &ArzSettings::showCommandsButtonInMessageField,
		.setter = &ArzSettings::setShowCommandsButtonInMessageField,
		.icon = { &st::messageFieldCommandsIcon },
	});
	arz.addSettingToggle({
		.id = u"arz/showAutoDeleteButtonInMessageField"_q,
		.title = tr::arz_MessageFieldElementTTL(),
		.getter = &ArzSettings::showAutoDeleteButtonInMessageField,
		.setter = &ArzSettings::setShowAutoDeleteButtonInMessageField,
		.icon = { &st::messageFieldTTLIcon },
	});
	arz.addSettingToggle({
		.id = u"arz/showEmojiButtonInMessageField"_q,
		.title = tr::arz_MessageFieldElementEmoji(),
		.getter = &ArzSettings::showEmojiButtonInMessageField,
		.setter = &ArzSettings::setShowEmojiButtonInMessageField,
		.icon = { &st::messageFieldEmojiIcon },
	});
	arz.addSettingToggle({
		.id = u"arz/showMicrophoneButtonInMessageField"_q,
		.title = tr::arz_MessageFieldElementVoice(),
		.getter = &ArzSettings::showMicrophoneButtonInMessageField,
		.setter = &ArzSettings::setShowMicrophoneButtonInMessageField,
		.icon = { &st::messageFieldVoiceIcon },
	});
	arz.addSettingToggle({
		.id = u"arz/showGiftButtonInMessageField"_q,
		.title = tr::lng_profile_action_short_gift(),
		.getter = &ArzSettings::showGiftButtonInMessageField,
		.setter = &ArzSettings::setShowGiftButtonInMessageField,
		.icon = { &st::settingsButtonIconGift },
	});
	arz.addSettingToggle({
		.id = u"arz/showAiEditorButtonInMessageField"_q,
		.title = tr::lng_ai_compose_title(),
		.getter = &ArzSettings::showAiEditorButtonInMessageField,
		.setter = &ArzSettings::setShowAiEditorButtonInMessageField,
		.icon = { &st::messageFieldCocoonAiIcon },
	});

	arz.addSectionDivider();
}

void BuildMessageFieldPopups(SectionBuilder &builder, ArzSectionBuilder &arz) {
	builder.addSubsectionTitle(tr::arz_MessageFieldPopupsHeader());

	arz.addSettingToggle({
		.id = u"arz/showAttachPopup"_q,
		.title = tr::arz_MessageFieldElementAttach(),
		.getter = &ArzSettings::showAttachPopup,
		.setter = &ArzSettings::setShowAttachPopup,
		.icon = { &st::messageFieldAttachIcon },
	});
	arz.addSettingToggle({
		.id = u"arz/showEmojiPopup"_q,
		.title = tr::arz_MessageFieldElementEmoji(),
		.getter = &ArzSettings::showEmojiPopup,
		.setter = &ArzSettings::setShowEmojiPopup,
		.icon = { &st::messageFieldEmojiIcon },
	});
}

const auto kMeta = BuildHelper({
	.id = ArzChats::Id(),
	.parentId = ArzMain::Id(),
	.title = &tr::arz_CategoryChats,
	.icon = &st::menuIconChatBubble,
}, [](SectionBuilder &builder) {
	auto arz = ArzSectionBuilder(builder);
	const auto previewState = std::make_shared<PreviewState>();

	builder.addSkip();
	BuildStickersAndEmoji(builder, arz);
	BuildGroupsAndChannels(builder, arz);
	BuildMarks(builder, arz, previewState);
	BuildWideMessagesMultiplier(builder, arz, previewState);
	BuildContextMenuElements(builder, arz);
	BuildMessageFieldElements(builder, arz);
	BuildMessageFieldPopups(builder, arz);
	builder.addSkip();
});

} // namespace

rpl::producer<QString> ArzChats::title() {
	return tr::arz_CategoryChats();
}

ArzChats::ArzChats(
		QWidget *parent,
		not_null<Window::SessionController*> controller)
: Section(parent, controller) {
	setupContent();
}

void ArzChats::setupContent() {
	const auto content = Ui::CreateChild<Ui::VerticalLayout>(this);
	build(content, kMeta.build);
	Ui::ResizeFitChild(this, content);
}

Type ArzChatsId() {
	return ArzChats::Id();
}

} // namespace Settings
