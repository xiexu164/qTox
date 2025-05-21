/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2013-2019 by The qTox Project Contributors
 * Copyright © 2024 The TokTok team.
 */

#include "profile.h"

#include "db/rawdatabase.h"
#include "settings.h"
#include "src/chatlog/chatlog.h"
#include "src/core/core.h"
#include "src/core/coreav.h"
#include "src/core/corefile.h"
#include "src/core/toxoptions.h"
#include "src/model/paths.h"
#include "src/nexus.h"
#include "src/persistence/productrepository.h" // Included for m_productRepository

#include <QDir>
#include <QFile>
#include <QStandardPaths>

#include <tox/tox.h>

namespace {
const QString AVATAR_FILENAME = "avatar";
} // namespace

Profile::Profile(const QString& name, const QString& path, const QString& password, Nexus& nexus)
    : m_name{name}
    , m_path{path}
    , m_settings{path}
    , m_db{nullptr} // Initialize m_db before m_productRepository
    , m_productRepository{nullptr} // Initialize m_productRepository's m_db to nullptr initially
    , m_nexus{nexus}
{
    qRegisterMetaType<RowId>();
    m_db = RawDatabase::open(getDbPath(), password, m_settings.getSalt());
    if (!m_db || !m_db->isOpen()) {
        qWarning() << "Profile::Profile: Failed to open database for" << name;
        m_valid = false;
        // m_productRepository's m_db remains nullptr, getProductRepository() will handle this
    } else {
        m_productRepository = ProductRepository(m_db.get()); // Construct ProductRepository with valid db
        if (!m_productRepository.initSchema()) {
            qWarning() << "Profile::Profile: Failed to initialize product schema for" << name;
            // Profile might still be valid for other operations, or set m_valid = false
        }
        m_valid = true; // Assuming DB open means basic validity
    }
    createFinish();
}

Profile::Profile(const QString& name, const QString& path, Nexus& nexus)
    : m_name{name}
    , m_path{path}
    , m_settings{path}
    , m_db{nullptr} // Initialize m_db before m_productRepository
    , m_productRepository{nullptr} // Initialize m_productRepository's m_db to nullptr initially
    , m_nexus{nexus}
{
    qRegisterMetaType<RowId>();
    m_db = RawDatabase::open(getDbPath(), {}, {}); // open unencrypted
    if (!m_db || !m_db->isOpen()) {
        qWarning() << "Profile::Profile: Failed to open unencrypted database for" << name;
        m_valid = false;
        // m_productRepository's m_db remains nullptr
    } else {
        m_productRepository = ProductRepository(m_db.get()); // Construct ProductRepository with valid db
        if (!m_productRepository.initSchema()) {
            qWarning() << "Profile::Profile: Failed to initialize product schema for unencrypted" << name;
        }
        m_valid = true;
    }
    loadFinish();
}


Profile::~Profile()
{
    if (m_core != nullptr) {
        m_settings.setNospam(m_core->getSelfId().getNospam());
        m_settings.setStatusMessage(m_core->getStatusMessage());
        m_settings.setStatus(m_core->getStatus());
        m_settings.setUsername(m_core->getUsername());
    }

    if (m_db && m_db->isOpen()) {
        m_db->sync();
    }

    delete m_core;
    delete m_history;
}

const QString& Profile::getName() const
{
    return m_name;
}

const QString& Profile::getPath() const
{
    return m_path;
}

Settings& Profile::getSettings()
{
    return m_settings;
}

const Settings& Profile::getSettings() const
{
    return m_settings;
}

FriendList* Profile::getFriends()
{
    return &m_friends;
}

const FriendList* Profile::getFriends() const
{
    return &m_friends;
}

Core& Profile::getCore()
{
    assert(m_core);
    return *m_core;
}

const Core& Profile::getCore() const
{
    assert(m_core);
    return *m_core;
}

Nexus& Profile::getNexus()
{
    return m_nexus;
}

const Nexus& Profile::getNexus() const
{
    return m_nexus;
}


IChatLog* Profile::getHistory() const
{
    return m_history;
}

RawDatabase* Profile::getDb()
{
    return m_db.get();
}

QPixmap Profile::getAvatar() const
{
    return m_avatar;
}

void Profile::setAvatar(const QPixmap& avatar)
{
    m_avatar = avatar;
    QString avatarPath = Path::ensurePathExists(m_path + "/");
    m_avatar.save(avatarPath + AVATAR_FILENAME, "PNG");
    emit selfAvatarChanged(m_avatar);
}

bool Profile::save(const QString& path)
{
    if (m_core == nullptr) {
        return false;
    }

    const QByteArray toxSaveData = m_core->getToxSaveData();
    if (toxSaveData.isEmpty()) {
        return false;
    }

    QFile toxSaveFile(path.isEmpty() ? m_path + Path::TOX_EXT_NAME : path);
    if (!toxSaveFile.open(QIODevice::WriteOnly)) {
        return false;
    }

    const qint64 bytesWritten = toxSaveFile.write(toxSaveData);
    toxSaveFile.close();
    return bytesWritten == toxSaveData.size();
}

bool Profile::isValid() const
{
    return m_valid;
}

void Profile::createFinish()
{
    if (!m_valid) {
        return;
    }

    m_history = new ChatLog(m_db);
    m_settings.setCreationDate(QDateTime::currentDateTime());
    m_valid = m_settings.save();
}

void Profile::loadFinish()
{
    if (!m_valid) {
        return;
    }

    if (!m_settings.load()) {
        qWarning() << "Couldn't load settings for profile" << m_name;
        m_valid = false;
        return;
    }

    m_history = new ChatLog(m_db);
    QString avatarPath = m_path + "/" + AVATAR_FILENAME;
    if (QFile::exists(avatarPath)) {
        m_avatar.load(avatarPath);
    }
}

QString Profile::getDbPath() const
{
    return Path::ensurePathExists(m_path + "/") + "history.db";
}

void Profile::startCore(IAudioControl& audio, CameraSource& cameraSource)
{
    QByteArray toxSaveData;
    QFile toxSaveFile(m_path + Path::TOX_EXT_NAME);
    if (toxSaveFile.open(QIODevice::ReadOnly)) {
        toxSaveData = toxSaveFile.readAll();
    }

    auto corePair = Core::makeToxCore(toxSaveData, m_settings, m_nexus);

    if (corePair.second != Core::ToxCoreErrors::OK) {
        qWarning() << "Core failed to start:" << static_cast<int>(corePair.second);
        m_valid = false;
        return;
    }

    m_core = corePair.first.release();
    m_core->setAv(new CoreAV(m_core, m_settings, audio, cameraSource));
    m_core->getCoreFile()->setFileTransferSettings(m_settings.getFileTransferSettings());
    
    // Set ProductRepository for Core
    // Check if m_productRepository's internal m_db is valid, which implies it was initialized.
    if (m_productRepository.m_db != nullptr) { 
         m_core->setProductRepository(&m_productRepository);
    } else {
        qWarning() << "Profile::startCore: ProductRepository not properly initialized (m_db is null), product features may not work.";
        // Attempt late initialization if m_db is now valid
        if (m_db && m_db->isOpen()) {
            qWarning() << "Profile::startCore: Attempting late initialization of ProductRepository.";
            m_productRepository = ProductRepository(m_db.get());
            if (m_productRepository.initSchema()) {
                m_core->setProductRepository(&m_productRepository);
            } else {
                qWarning() << "Profile::startCore: Late initialization of product schema failed.";
            }
        }
    }

    m_core->start();
    m_loaded = true;
    m_valid = true;
    m_lastUsed = QDateTime::currentDateTime();
    m_settings.setLastUsed(m_lastUsed);
}

bool Profile::isLoaded() const
{
    return m_loaded;
}

void Profile::setLastUsed(const QDateTime& lastUsed)
{
    m_lastUsed = lastUsed;
}

QDateTime Profile::getLastUsed() const
{
    return m_lastUsed;
}

QPixmap Profile::loadAvatar(const ToxPk& pk) const
{
    Q_UNUSED(pk)
    // TODO: Implement avatar loading for contacts if needed, or remove if only self-avatar is handled by Profile
    return {};
}


void Profile::addFriend(Friend* frnd)
{
    m_friends.addFriend(frnd);
}

void Profile::removeFriend(const ToxPk& friendId)
{
    m_friends.removeFriend(friendId);
}

bool Profile::friendExists(const ToxPk& friendId) const
{
    return m_friends.friendExists(friendId);
}

QList<Friend*> Profile::getAllFriends() const
{
    return m_friends.getAllFriends();
}

Friend* Profile::findFriend(const ToxPk& friendId)
{
    return m_friends.findFriend(friendId);
}

bool Profile::addConference(Conference* conference)
{
    return m_conferences.addConference(conference);
}

void Profile::removeConference(const ConferenceId& conferenceId)
{
    m_conferences.removeConference(conferenceId);
}

bool Profile::conferenceExists(const ConferenceId& conferenceId) const
{
    return m_conferences.conferenceExists(conferenceId);
}

QList<Conference*> Profile::getAllConferences() const
{
    return m_conferences.getAllConferences();
}

Conference* Profile::findConference(const ConferenceId& conferenceId)
{
    return m_conferences.findConference(conferenceId);
}

ProductRepository* Profile::getProductRepository()
{
    // Check if the internal m_db of m_productRepository is set.
    // This indicates if it was properly initialized.
    if (m_productRepository.m_db == nullptr) {
        qWarning() << "Profile::getProductRepository: ProductRepository's database is not set (m_productRepository.m_db is null).";
        // Attempt to initialize it if m_db is available now
        if (m_db && m_db->isOpen()) {
            qWarning() << "Profile::getProductRepository: Attempting late initialization of ProductRepository.";
            m_productRepository = ProductRepository(m_db.get()); // Re-construct
            if (!m_productRepository.initSchema()) {
                 qWarning() << "Profile::getProductRepository: Late init of product schema failed for profile" << m_name;
                 // Even if schema init fails, m_productRepository.m_db is now set.
                 // Further calls to getProductRepository() won't try to re-init schema unless m_db becomes null again.
            }
        } else {
            qWarning() << "Profile::getProductRepository: Main database (m_db) is not available for ProductRepository initialization.";
            return nullptr; // Cannot return a valid repository
        }
    }
    return &m_productRepository;
}
