/* SPDX-License-Identifier: MIT */
#include "RoomDialog.h"

#include "RelayDialog.h"

#include <QCheckBox>
#include <QClipboard>
#include <QFont>
#include <QFormLayout>
#include <QGroupBox>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRadioButton>
#include <QStackedWidget>
#include <QVBoxLayout>

using NetplayServers::Room;

namespace {

QLabel* text(const QString& words) {
	QLabel* label = new QLabel(words);
	label->setTextFormat(Qt::PlainText);
	label->setWordWrap(true);
	return label;
}

}

RoomDialog::RoomDialog(LauncherCore* core, std::function<const Game*()> game, QWidget* parent)
	: QDialog(parent)
	, m_core(core)
	, m_room(core->friends())
	, m_game(game) {
	setWindowTitle(tr("Play with friends"));
	resize(540, 460);
	m_pages = new QStackedWidget;
	QVBoxLayout* layout = new QVBoxLayout(this);
	layout->addWidget(m_pages);

	QWidget* setup = new QWidget;
	QVBoxLayout* setupLayout = new QVBoxLayout(setup);
	setupLayout->setContentsMargins(0, 0, 0, 0);
	setupLayout->addWidget(text(tr("A room is a private server for you and your friends. It needs no other game server, so it works even when they are down.")));
	QGroupBox* joinBox = new QGroupBox(tr("A friend's room"));
	QHBoxLayout* joinLayout = new QHBoxLayout(joinBox);
	m_code = new QLineEdit;
	m_code->setPlaceholderText(tr("Room code: ABCD-EFGH-JKMN-PQRS"));
	m_code->setMaxLength(300);
	m_join = new QPushButton(tr("Join"));
	joinLayout->addWidget(m_code, 1);
	joinLayout->addWidget(m_join);
	setupLayout->addWidget(joinBox);
	QGroupBox* hostBox = new QGroupBox(tr("A room of your own"));
	QFormLayout* form = new QFormLayout(hostBox);
	m_name = new QLineEdit;
	m_name->setMaxLength(48);
	m_name->setPlaceholderText(tr("My room"));
	form->addRow(tr("Name:"), m_name);
	m_forGame = text(QString());
	form->addRow(tr("Game:"), m_forGame);
	m_lobby = new QRadioButton(tr("Lobby: this game, which friends start at once"));
	QRadioButton* server = new QRadioButton(tr("Temporary server: any game of its kind, until you close it"));
	m_lobby->setChecked(true);
	form->addRow(m_lobby);
	form->addRow(server);
	m_host = new QPushButton(tr("Open the room"));
	form->addRow(m_host);
	setupLayout->addWidget(hostBox);
	QLabel* safety = text(tr("In a room, friends can reach its game server and nothing else on your computer or network. "
	                         "Instead of your IP address they see a made-up one, and a new one for every match."));
	safety->setObjectName("dim");
	setupLayout->addWidget(safety);
	QCheckBox* hide = new QCheckBox(tr("Hide my IP address in rooms (safer, with more delay)"));
	hide->setToolTip(tr("On: everything goes through a relay near you (Cloudflare's, or else volunteers' computers in the Yggdrasil network), so nobody in the room can find your IP address, but matches have more delay.\nOff: the computers connect directly when they can, which plays best, but somebody with the right tools could find it.\nIt counts from the next room you open or join."));
	hide->setChecked(m_core->hideInRooms());
	connect(hide, &QCheckBox::toggled, m_core, &LauncherCore::setHideInRooms);
	setupLayout->addWidget(hide);
	QHBoxLayout* relayLine = new QHBoxLayout;
	QPushButton* relay = new QPushButton(tr("Your community's own relay..."));
	relay->setToolTip(tr("For a community that plays a lot: a free relay of its own at Cloudflare, which its rooms and their guests use instead of the shared one."));
	connect(relay, &QPushButton::clicked, this, &RoomDialog::openRelay);
	relayLine->addWidget(relay);
	relayLine->addStretch();
	setupLayout->addLayout(relayLine);
	m_problem = text(QString());
	setupLayout->addWidget(m_problem);
	setupLayout->addStretch();
	m_pages->addWidget(setup);

	QWidget* inside = new QWidget;
	QVBoxLayout* insideLayout = new QVBoxLayout(inside);
	insideLayout->setContentsMargins(0, 0, 0, 0);
	m_title = text(QString());
	m_title->setObjectName("gameTitle");
	insideLayout->addWidget(m_title);
	m_state = text(QString());
	insideLayout->addWidget(m_state);
	m_slow = text(QString());
	m_slow->setObjectName("slow");
	insideLayout->addWidget(m_slow);
	m_relayTip = new QWidget;
	QHBoxLayout* tipLayout = new QHBoxLayout(m_relayTip);
	tipLayout->setContentsMargins(0, 6, 0, 6);
	m_relayTipText = text(QString());
	tipLayout->addWidget(m_relayTipText, 1);
	QPushButton* tipYes = new QPushButton(tr("Set it up"));
	QPushButton* tipNo = new QPushButton(tr("Not now"));
	tipLayout->addWidget(tipYes);
	tipLayout->addWidget(tipNo);
	connect(tipYes, &QPushButton::clicked, this, &RoomDialog::openRelay);
	connect(tipNo, &QPushButton::clicked, this, [this]() {
		if (!m_room->relayFull()) {
			m_core->dismissRelayTip();
		}
		m_relayTipHidden = true;
		refresh();
	});
	insideLayout->addWidget(m_relayTip);
	m_codeBox = new QWidget;
	QVBoxLayout* codeLayout = new QVBoxLayout(m_codeBox);
	codeLayout->setContentsMargins(0, 12, 0, 12);
	codeLayout->addWidget(text(tr("Give your friends this code:")));
	m_roomCode = new QLabel;
	m_roomCode->setTextFormat(Qt::PlainText);
	m_roomCode->setTextInteractionFlags(Qt::TextSelectableByMouse);
	QFont code(QStringLiteral("monospace"));
	code.setStyleHint(QFont::Monospace);
	code.setPointSizeF(m_state->font().pointSizeF() * 1.7);
	m_roomCode->setFont(code);
	codeLayout->addWidget(m_roomCode);
	QHBoxLayout* copyLine = new QHBoxLayout;
	QPushButton* copy = new QPushButton(tr("Copy the code"));
	copyLine->addWidget(copy);
	copyLine->addStretch();
	codeLayout->addLayout(copyLine);
	insideLayout->addWidget(m_codeBox);
	insideLayout->addStretch();
	QHBoxLayout* buttons = new QHBoxLayout;
	buttons->addStretch();
	m_leave = new QPushButton;
	buttons->addWidget(m_leave);
	insideLayout->addLayout(buttons);
	m_pages->addWidget(inside);

	connect(m_join, &QPushButton::clicked, this, [this]() { m_room->join(m_code->text(), QString()); });
	connect(m_host, &QPushButton::clicked, this, &RoomDialog::host);
	connect(copy, &QPushButton::clicked, this, [this]() { QGuiApplication::clipboard()->setText(m_room->code()); });
	connect(m_leave, &QPushButton::clicked, this, [this]() {
		if (!m_room->hosting() || m_room->guests() == 0 ||
		    QMessageBox::question(this, tr("Close the room"), tr("Everyone in the room loses the connection, and matches in it end. Close it?")) == QMessageBox::Yes) {
			m_room->leave();
		}
	});
	for (QPushButton* b : findChildren<QPushButton*>()) {
		b->setAutoDefault(false);
	}
	m_join->setDefault(true);   // Enter in the code's field
	connect(m_room, &Room::changed, this, &RoomDialog::refresh);
	connect(m_room, &Room::opened, this, [this]() { m_playSoon = m_room->type() == Room::Type::Lobby && !m_room->hosting(); });
	connect(m_room, &Room::guestCame, this, [this]() {
		// the host gives the code out first, and starts when a friend comes
		if (m_room->type() == Room::Type::Lobby && m_room->guests() == 1) {
			playLobby();
		}
	});
	connect(m_room, &Room::closed, this, [this]() { m_playSoon = false; });
	connect(m_core, &LauncherCore::stateChanged, this, [this](LauncherCore::State state) {
		if (m_playSoon && state == LauncherCore::State::Online && m_core->inFriendsRoom()) {
			m_playSoon = false;
			playLobby();
		}
		refresh();
	});
	refresh();
}

void RoomDialog::host() {
	const Game* game = m_game();
	if (!game) {
		return;
	}
	QString name = m_name->text().trimmed();
	// IKEMEN GO's rooms are for one game of it, which the game's id tells
	m_room->host(name.isEmpty() ? tr("%1's room").arg(m_core->playerName()) : name, game->kind,
	             m_lobby->isChecked() ? Room::Type::Lobby : Room::Type::Server,
	             game->kind == QLatin1String("ikemen") ? game->ikemenGame : game->title);
}

void RoomDialog::openRelay() {
	NetplayServers::RelayDialog::open(this, m_core->relay(), [this](const QString& url) {
		m_core->setRelay(url);
		m_relayTipHidden = true;
		refresh();
	});
}

void RoomDialog::playLobby() {
	const Game* game = m_game();
	// IKEMEN GO's own menus have its lobbies: the player opens them with Play online
	if (game && game->matchesInLauncher() && game->kind == m_room->kind() && m_core->state() == LauncherCore::State::Online) {
		m_core->findMatch(game->id);
	}
}

void RoomDialog::refresh() {
	const bool active = m_room->active();
	const Game* game = m_game();
	m_pages->setCurrentIndex(active ? 1 : 0);
	m_forGame->setText(game ? game->title : tr("Choose a game in the list first"));
	m_host->setEnabled(game && m_core->mayChangeRoom());
	m_join->setEnabled(m_core->mayChangeRoom());
	m_problem->setText(active ? QString() : m_room->problem());
	m_leave->setEnabled(m_core->mayChangeRoom());
	if (!active) {
		m_relayTipHidden = false;   // asked again in the next room
		return;
	}
	// A community's host, or anyone once the shared relay is full, is asked whether they
	// want a relay of their own.
	const bool full = m_room->relayFull();
	const bool community = m_room->hosting() && m_room->type() == Room::Type::Server && !m_core->relayTipDismissed();
	m_relayTip->setVisible(m_core->relay().isEmpty() && !m_relayTipHidden && (full || community));
	m_relayTipText->setText(full
	    ? tr("The shared relay is full this month, so the matches of players who hide their IP address go a slower way. "
	         "A community can set up a free relay of its own in a few minutes.")
	    : tr("Hosting for a community? Give it a free relay of its own at Cloudflare, so its rooms never wait for the shared one."));
	const bool open = m_room->state() == Room::State::Open;
	QString title = m_room->name();
	if (!open && m_room->port() == 0) {
		title = m_room->hosting() ? tr("Opening the room...") : tr("Looking for the room...");
	} else if (!m_room->game().isEmpty()) {
		title = tr("%1: %2").arg(m_room->name(), m_room->game());
	}
	m_title->setText(title);
	QStringList lines;
	if (open) {
		lines << (m_room->hosting() ? tr("Your room is open.") : tr("You are in the room."));
		if (m_room->hosting()) {
			lines << (m_room->guests() == 0 ? tr("Nobody else is in it yet.")
			          : m_room->guests() == 1 ? tr("1 friend is in it.") : tr("%1 friends are in it.").arg(m_room->guests()));
			if (m_room->findable()) {
				lines << tr("Friends can find it from anywhere.");
			}
		}
		Game g;
		g.kind = m_room->kind();
		lines << QString() << (g.matchesInLauncher()
		                           ? tr("It is for %1 games: choose the game in the launcher, then Find a match.").arg(g.kindLabel())
		                           : tr("It is for %1: choose the game in the launcher, then Play online.").arg(g.kindLabel()));
	} else if (m_room->state() == Room::State::Waiting) {
		lines << tr("The connection to the room's host was lost. Trying again...");
	} else {
		lines << tr("This can take a minute.");
	}
	if (!m_room->problem().isEmpty()) {
		lines << m_room->problem();
	}
	m_state->setText(lines.join(QLatin1Char('\n')));
	m_slow->setText(m_room->slow());
	m_slow->setVisible(!m_room->slow().isEmpty());
	m_codeBox->setVisible(m_room->hosting() && open);
	m_roomCode->setText(m_room->code());
	m_leave->setText(m_room->hosting() ? tr("Close the room") : tr("Leave the room"));
}
