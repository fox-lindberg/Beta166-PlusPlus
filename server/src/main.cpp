// File: main.cpp
// Role: Headless Beta 1.6.6 dedicated server supporting Protocol v13 handshake/login,
//       spawn position, and sending a real generated chunk over TCP.
#include "b166/block/Block.hpp"
#include "b166/item/Item.hpp"
#include "b166/net/Packet.hpp"
#include "b166/net/TcpSocket.hpp"
#include "b166/server/PropertyManager.hpp"
#include "b166/util/Types.hpp"
#include "b166/world/biome/WorldChunkManager.hpp"
#include "b166/world/gen/ChunkProviderGenerate.hpp"

#include <cstdlib>
#include <iostream>
#include <string_view>

namespace {
void sendPacket(b166::net::TcpSocket& sock, const b166::net::Packet& p) {
    b166::DataOutput out;
    b166::net::Packet::writeFramed(p, out);
    sock.sendAll(out.buffer().data(), out.buffer().size());
}
} // namespace

int main(int argc, char** argv) {
    bool checkOnly = false;
    b166::u16 port = 25565;
    b166::i64 seed = 404LL;

    for (int i = 1; i < argc; ++i) {
        std::string_view arg(argv[i]);
        if (arg == "--check") {
            checkOnly = true;
        } else if (arg == "--port" && i + 1 < argc) {
            port = static_cast<b166::u16>(std::atoi(argv[++i]));
        } else if (arg == "--seed" && i + 1 < argc) {
            seed = std::atoll(argv[++i]);
        }
    }

    std::cout << "Minecraft Beta 1.6.6 C++ Server (Protocol v" << b166::kProtocolVersion << ")\n";
    if (checkOnly) {
        return 0;
    }

    b166::server::PropertyManager props("server.properties");
    const std::string levelName = props.getString("level-name", "world");
    const bool onlineMode = props.getBool("online-mode", false);
    const b166::i32 configuredPort = props.getInt("server-port", static_cast<b166::i32>(port));
    const std::string seedStr = props.getString("level-seed", std::to_string(seed));
    props.getInt("max-players", 20);
    props.getBool("spawn-monsters", true);
    props.getBool("spawn-animals", true);
    props.getBool("pvp", true);
    props.getBool("allow-nether", true);
    props.save();

    if (port == 25565) port = static_cast<b166::u16>(configuredPort);
    if (seed == 404LL && !seedStr.empty()) seed = std::atoll(seedStr.c_str());

    b166::Block::init();
    b166::Item::init();
    b166::WorldChunkManager wcm(seed);
    b166::ChunkProviderGenerate gen(seed, wcm);

    b166::net::TcpSocket listener;
    if (!listener.listen(port)) {
        std::cerr << "Failed to bind port " << port << "\n";
        return 1;
    }

    std::cout << "World='" << levelName << "' listening on port " << port
              << " (seed=" << seed << ", online-mode=" << (onlineMode ? "true" : "false") << ")\n";
    while (true) {
        b166::net::TcpSocket client = listener.accept();
        if (!client.isValid()) continue;

        std::uint8_t buf[1024]{};
        std::size_t n = client.recvSome(buf, sizeof(buf));
        if (n == 0) continue;

        try {
            b166::DataInput in(buf, n);
            auto pkt = b166::net::Packet::readFramed(in);
            if (pkt && pkt->packetId() == 2) {
                // Offline-mode handshake reply: "-".
                b166::net::Packet2Handshake reply;
                reply.username = "-";
                sendPacket(client, reply);

                // Wait for Packet1Login.
                n = client.recvSome(buf, sizeof(buf));
                if (n == 0) continue;
                b166::DataInput lin(buf, n);
                auto loginPkt = b166::net::Packet::readFramed(lin);
                if (loginPkt && loginPkt->packetId() == 1) {
                    auto& req = dynamic_cast<b166::net::Packet1Login&>(*loginPkt);
                    if (req.protocolVersion != b166::kProtocolVersion) {
                        b166::net::Packet255KickDisconnect kick;
                        kick.reason = "Outdated client! Expected Beta 1.6.6 (protocol 13).";
                        sendPacket(client, kick);
                        continue;
                    }

                    b166::net::Packet1Login resp;
                    resp.protocolVersion = 0; // Entity ID in S->C Packet1Login
                    resp.username = "";
                    resp.mapSeed = seed;
                    resp.dimension = 0;
                    sendPacket(client, resp);

                    b166::net::Packet6SpawnPosition spawn;
                    spawn.x = 8; spawn.y = 70; spawn.z = 8;
                    sendPacket(client, spawn);

                    // Stream spawn chunk (0,0) generated identically to vanilla Beta 1.6.6.
                    b166::Chunk c = gen.provideChunk(0, 0);
                    b166::net::Packet50PreChunk pre;
                    pre.x = 0; pre.z = 0; pre.mode = true;
                    sendPacket(client, pre);

                    b166::net::Packet51MapChunk mc;
                    mc.xPosition = 0; mc.yPosition = 0; mc.zPosition = 0;
                    mc.xSize = 16; mc.ySize = 128; mc.zSize = 16;
                    mc.chunkData.insert(mc.chunkData.end(), c.blocks.begin(), c.blocks.end());
                    mc.chunkData.insert(mc.chunkData.end(), c.data.data.begin(), c.data.data.end());
                    mc.chunkData.insert(mc.chunkData.end(), c.blocklightMap.data.begin(), c.blocklightMap.data.end());
                    mc.chunkData.insert(mc.chunkData.end(), c.skylightMap.data.begin(), c.skylightMap.data.end());
                    sendPacket(client, mc);

                    std::cout << req.username << " logged in and received spawn chunk (0, 0).\n";
                }
            }
        } catch (const std::exception& ex) {
            std::cerr << "Client session error: " << ex.what() << "\n";
        }
    }
    return 0;
}
