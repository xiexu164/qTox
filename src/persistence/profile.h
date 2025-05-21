/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2013-2019 by The qTox Project Contributors
 * Copyright © 2024 The TokTok team.
 */

#pragma once

#include "db/rawdatabase.h"
#include "settings.h"
#include "src/chatlog/ichatlog.h"
#include "src/conferencelist.h"
#include "src/core/conferenceid.h"
#include "src/core/core.h"
#include "src/core/toxpk.h"
#include "src/friendlist.h"
#include "src/model/conference.h"
#include "src/model/friend.h"
#include "src/util/path.h"
#include "src/persistence/productrepository.h" // Added include

#include <QDateTime>
#include <QList>
#include <QObject>
#include <QPixmap>
#include <QString>
#include <QVector>

#include <memory>

class Nexus;

class Profile final : public QObject
{
    Q_OBJECT

public:
    Profile(const QString& name, const QString& path, const QString& password, Nexus& nexus);
    Profile(const QString& name, const QString& path, Nexus& nexus);
    ~Profile() override;

    const QString& getName() const;
    const QString& getPath() const;

    Settings& getSettings();
    const Settings& getSettings() const;

    // Getters for friend list and core for convenience
    FriendList* getFriends();
    const FriendList* getFriends() const;
    Core& getCore();
    const Core& getCore() const;
    Nexus& getNexus();
    const Nexus& getNexus() const;

    IChatLog* getHistory() const;
    RawDatabase* getDb();

    QPixmap getAvatar() const;
    void setAvatar(const QPixmap& avatar);

    bool save(const QString& path = {});
    bool isValid() const;

    void startCore(IAudioControl& audio, CameraSource& cameraSource);
    bool isLoaded() const;
    void setLastUsed(const QDateTime& lastUsed);
    QDateTime getLastUsed() const;
    QPixmap loadAvatar(const ToxPk& pk) const;

    void addFriend(Friend* frnd);
    void removeFriend(const ToxPk& friendId);
    bool friendExists(const ToxPk& friendId) const;
    QList<Friend*> getAllFriends() const;
    Friend* findFriend(const ToxPk& friendId);

    bool addConference(Conference* conference);
    void removeConference(const ConferenceId& conferenceId);
    bool conferenceExists(const ConferenceId& conferenceId) const;
    QList<Conference*> getAllConferences() const;
    Conference* findConference(const ConferenceId& conferenceId);

    ProductRepository* getProductRepository(); // Added getter

signals:
    void selfAvatarChanged(const QPixmap& avatar);
    void friendAvatarSet(const ToxPk& pk, const QPixmap& avatar);
    void friendAvatarRemoved(const ToxPk& pk);

private:
    Profile() = delete;
    Profile(const Profile&) = delete;
    Profile& operator=(const Profile&) = delete;
    Profile(Profile&&) = delete;
    Profile& operator=(Profile&&) = delete;

    void createFinish();
    void loadFinish();
    QString getDbPath() const;

    bool m_valid = false;
    QString m_name;
    QString m_path;
    std::shared_ptr<RawDatabase> m_db;
    Settings m_settings;
    IChatLog* m_history = nullptr;
    Core* m_core = nullptr;
    FriendList m_friends;
    ConferenceList m_conferences;
    ProductRepository m_productRepository; // Added member
    QPixmap m_avatar;
    QDateTime m_lastUsed;
    bool m_loaded = false;
    Nexus& m_nexus;
};

#endif // PROFILE_H
