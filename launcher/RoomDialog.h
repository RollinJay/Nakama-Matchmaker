/* SPDX-License-Identifier: MIT */
#pragma once

#include "GameCatalog.h"
#include "LauncherCore.h"

#include <QDialog>

#include <functional>

class QLabel;
class QLineEdit;
class QPushButton;
class QRadioButton;
class QStackedWidget;

/* Play with friends (docs/rooms.md): opens a room for the chosen game, or goes into one
 * with its code. The room stays open when the dialog closes. */
class RoomDialog : public QDialog {
	Q_OBJECT

public:
	/* game: the one chosen in the launcher's list, or nullptr. */
	RoomDialog(LauncherCore*, std::function<const Game*()> game, QWidget* parent = nullptr);
	void refresh();

private:
	void host();
	/* A lobby's players look for their match at once. */
	void playLobby();
	void openRelay();

	LauncherCore* m_core;
	NetplayServers::Room* m_room;
	std::function<const Game*()> m_game;
	bool m_playSoon = false;

	QStackedWidget* m_pages;
	QLineEdit* m_code;
	QLineEdit* m_name;
	QLabel* m_forGame;
	QRadioButton* m_lobby;
	QPushButton* m_host;
	QPushButton* m_join;
	QLabel* m_problem;

	QLabel* m_title;
	QLabel* m_state;
	QLabel* m_slow;
	QWidget* m_relayTip;
	QLabel* m_relayTipText;
	bool m_relayTipHidden = false;   // for this room
	QWidget* m_codeBox;
	QLabel* m_roomCode;
	QPushButton* m_leave;
};
