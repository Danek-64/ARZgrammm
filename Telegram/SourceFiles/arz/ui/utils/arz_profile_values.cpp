// This is the source code of ARZGram for Desktop.
//
// We do not and cannot prevent the use of our code,
// but be respectful and credit the original author.
//
// Copyright @Radolyn, 2026
#include "arz/ui/utils/arz_profile_values.h"

#include "arz/arz_settings.h"
#include "arz/utils/telegram_helpers.h"
#include "data/data_peer.h"
#include "lang/lang_text_entity.h"

namespace {

constexpr auto kMaxChannelId = -1000000000000;

} // namespace

QString IDString(not_null<PeerData*> peer) {
	auto resultId = QString::number(getBareID(peer));

	const auto &settings = ArzSettings::getInstance();
	if (settings.showPeerId() == PeerIdDisplay::BotApi) {
		if (peer->isChannel()) {
			resultId = QString::number(
				peerToChannel(peer->id).bare - kMaxChannelId).prepend('-');
		} else if (peer->isChat()) {
			resultId.prepend('-');
		}
	}

	return resultId;
}

QString IDString(MsgId topicRootId) {
	return QString::number(topicRootId.bare);
}

rpl::producer<TextWithEntities> IDValue(not_null<PeerData*> peer) {
	return ArzSettings::getInstance().showPeerIdValue(
	) | rpl::map([=](PeerIdDisplay display) {
		return (display == PeerIdDisplay::Hidden)
			? tr::marked()
			: tr::marked(IDString(peer));
	});
}

rpl::producer<TextWithEntities> IDValue(MsgId topicRootId) {
	return ArzSettings::getInstance().showPeerIdValue(
	) | rpl::map([=](PeerIdDisplay display) {
		return (display == PeerIdDisplay::Hidden)
			? tr::marked()
			: tr::marked(IDString(topicRootId));
	});
}
