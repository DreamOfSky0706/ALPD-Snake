#pragma once
#include "Common.h"
#include "NetCommon.h"
#include <string>
#include <vector>
#include <mutex>
#include <map>

namespace NetworkHelper
{
    struct room_list_t;
    struct room_t;
    class ClientHelper;
}

class NetClient
{
    NetworkHelper::ClientHelper* client_{};
    bool connected_{};
    bool inRoom_{};
    bool isHost_{};
    uint32_t roomId_{};
    std::string myName_;

    struct QueuedMsg
    {
        std::string senderName;
        std::string senderIp;
        std::vector<char> data;
        uint32_t len;
    };

    std::vector<QueuedMsg> inbox_;
    std::mutex inboxMtx_;
    std::vector<std::string> playerNames_;
    int playerCount_{ 1 };
    double sendThrottle_{ 0 };

public:
    static NetClient& Get()
    {
        static NetClient inst;
        return inst;
    }

    bool connect(const char* ip, int port, const char* name);
    void disconnect();

    bool isConnected() const
    {
        return connected_;
    }

    bool isInRoom() const
    {
        return inRoom_;
    }

    bool isHosting() const
    {
        return isHost_;
    }

    uint32_t roomID() const
    {
        return roomId_;
    }

    const std::string& myName() const
    {
        return myName_;
    }

    bool getRoomList(std::vector<std::tuple<uint32_t, uint32_t, std::string>>& rooms);
    bool createRoom(const char* roomName);
    bool joinRoom(uint32_t id);
    bool leaveRoom();
    bool getRoomInfo(uint32_t& memberCount, std::vector<std::string>& names);
    bool sendBinary(const char* data, uint32_t len);
    bool sendBinary(const BinWriter& w)
    {
        return sendBinary(w.data(), w.size());
    }
    void pollMessages();
    int messageCount();
    bool popMessage(std::string& senderName, std::vector<char>& data, uint32_t& len);
    void setPlayerList(const std::vector<std::string>& names)
    {
        playerNames_ = names;
        playerCount_ = (int)names.size();
    }
    const std::vector<std::string>& playerList() const
    {
        return playerNames_;
    }
    int playerCount() const
    {
        return playerCount_;
    }
    int myIndexInList() const
    {
        for (int i = 0; i < (int)playerNames_.size(); ++i)
        {
            if (playerNames_[i] == myName_)
            {
                return i;
            }
        }
        return 0;
    }

private:
    NetClient() = default;
    ~NetClient();
};
