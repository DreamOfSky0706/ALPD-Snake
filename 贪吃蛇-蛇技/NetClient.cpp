#include "NetClient.h"
#include "Client.h"

bool NetClient::connect(const char* ip, int port, const char* name)
{
    if (connected_)
    {
        disconnect();
    }
    client_ = new NetworkHelper::ClientHelper();
    if (!client_->connectToServer(ip, port, name))
    {
        delete client_;
        client_ = nullptr;
        return false;
    }
    connected_ = true;
    myName_ = name;
    return true;
}

void NetClient::disconnect()
{
    if (client_)
    {
        if (inRoom_)
        {
            client_->disconnectFromRoom();
            inRoom_ = false;
        }
        client_->disconnectFromServer();
        delete client_;
        client_ = nullptr;
    }
    connected_ = false;
    inRoom_ = false;
    isHost_ = false;
    playerNames_.clear();
    playerCount_ = 1;
}

NetClient::~NetClient()
{
    disconnect();
}

bool NetClient::getRoomList(std::vector<std::tuple<uint32_t, uint32_t, std::string>>& rooms)
{
    if (!client_)
    {
        return false;
    }
    NetworkHelper::room_list_t rlt;
    if (!client_->getRoomList(rlt))
    {
        return false;
    }
    rooms.clear();
    for (uint32_t i = 0; i < rlt.roomNum; ++i)
    {
        rooms.push_back({ rlt.rooms[i].roomId, rlt.rooms[i].existing, std::string(rlt.rooms[i].roomName) });
    }
    return true;
}

bool NetClient::createRoom(const char* roomName)
{
    if (!client_)
    {
        return false;
    }
    if (!client_->hostNewRoom(roomName, roomId_))
    {
        return false;
    }
    inRoom_ = true;
    isHost_ = true;
    return true;
}

bool NetClient::joinRoom(uint32_t id)
{
    if (!client_)
    {
        return false;
    }
    if (!client_->connectToRoom(id))
    {
        return false;
    }
    roomId_ = id;
    inRoom_ = true;
    isHost_ = false;
    return true;
}

bool NetClient::leaveRoom()
{
    if (!client_)
    {
        return false;
    }
    bool ok = client_->disconnectFromRoom();
    inRoom_ = false;
    isHost_ = false;
    return ok;
}

bool NetClient::getRoomInfo(uint32_t& memberCount, std::vector<std::string>& names)
{
    if (!client_)
    {
        return false;
    }
    NetworkHelper::room_t room;
    if (!client_->getRoomInfo(roomId_, room))
    {
        return false;
    }
    memberCount = room.existing;
    names.clear();
    for (uint32_t i = 0; i < room.existing; ++i)
    {
        names.push_back(std::string(room.everyOne[i].name));
    }
    return true;
}

bool NetClient::sendBinary(const char* data, uint32_t len)
{
    if (!client_ || !inRoom_)
    {
        return false;
    }
    return client_->sendBinaryMsgAsync(data, len);
}

void NetClient::pollMessages()
{
    if (!client_)
    {
        return;
    }
    NetworkHelper::msg_package_t pkg;
    while (client_->recvMsg(pkg))
    {
        for (uint32_t i = 0; i < pkg.msgNum; ++i)
        {
            auto* m = pkg.msgs[i];
            if (m->msgLen > 0 && m->msgContent)
            {
                QueuedMsg qm;
                qm.senderName = m->name;
                qm.senderIp = m->ip;
                qm.len = m->msgLen;
                qm.data.assign(m->msgContent, m->msgContent + m->msgLen);
                std::lock_guard<std::mutex> lk(inboxMtx_);
                inbox_.push_back(std::move(qm));
            }
        }
    }
}

int NetClient::messageCount()
{
    std::lock_guard<std::mutex> lk(inboxMtx_);
    return (int)inbox_.size();
}

bool NetClient::popMessage(std::string& senderName, std::vector<char>& data, uint32_t& len)
{
    std::lock_guard<std::mutex> lk(inboxMtx_);
    if (inbox_.empty())
    {
        return false;
    }
    auto& front = inbox_.front();
    senderName = std::move(front.senderName);
    data = std::move(front.data);
    len = front.len;
    inbox_.erase(inbox_.begin());
    return true;
}
