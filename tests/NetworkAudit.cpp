#include <net/NetworkManager.hpp>
#include <chrono>
#include <iostream>
#include <thread>

static void waitForPackets() { std::this_thread::sleep_for(std::chrono::milliseconds(25)); }
int main() {
    // Diagnostic only: records the existing protocol's behavior without changing it.
    NetworkManager host, client;
    if (!host.startServer(28888)) return 1;
    std::cout << "host_start_last_error=" << WSAGetLastError() << '\n';
    if (!client.startClient("127.0.0.1", 28888)) return 1;
    std::cout << "client_start_last_error=" << WSAGetLastError() << '\n';
    waitForPackets(); host.poll();
    std::cout << "join_observed=" << host.m_hasPeer << '\n';
    if (!host.m_hasPeer) {
        std::cerr << "No local JOIN received; check port 28888 and execution restrictions. Audit inconclusive.\n";
        client.shutdown(); host.shutdown(); return 2;
    }
    std::cout << "client_connected_before_ack=" << client.connected() << '\n';
    SOCKET rogue = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    sockaddr_in destination{};
    destination.sin_family = AF_INET; destination.sin_port = htons(28888);
    inet_pton(AF_INET, "127.0.0.1", &destination.sin_addr);
    InputMsg invalid{};
    invalid.moveX = 7; invalid.weapon = 99; invalid.fire = 2;
    int sent = sendto(rogue, reinterpret_cast<const char*>(&invalid), sizeof(invalid), 0,
                      reinterpret_cast<const sockaddr*>(&destination), sizeof(destination));
    std::cout << "probe_send_bytes=" << sent << ", last_error=" << WSAGetLastError() << '\n';
    waitForPackets(); host.poll();
    std::cout << "third_party_invalid_input_accepted=" << (sent == sizeof(invalid) && host.hasInput()
        && host.lastInput().moveX == 7 && host.lastInput().weapon == 99) << '\n';
    host.clearInput();
    // A burst is intentionally queued before a single poll.
    for (int i = 1; i <= 3; ++i) {
        InputMsg msg{}; msg.moveX = static_cast<float>(i);
        client.sendInput(msg);
    }
    waitForPackets(); host.poll();
    std::cout << "first_poll_of_three_inputs_moveX=" << host.lastInput().moveX << '\n';
    host.poll(); host.poll();
    std::vector<EntityState> states(10, EntityState{1, 0, 2000, 2000});
    host.sentStates(states); waitForPackets(); client.poll();
    std::cout << "small_snapshot_entities=" << client.getLatestState().size() << '\n';
    states.resize(4097);
    host.sentStates(states); waitForPackets(); client.poll();
    std::cout << "oversized_receive_retained_old_entities=" << client.getLatestState().size() << '\n';
    std::cout << "oversized_receive_winsock_error=" << WSAGetLastError() << '\n';
    states.resize(5040);
    WSASetLastError(0);
    host.sentStates(states);
    std::cout << "oversized_send_winsock_error=" << WSAGetLastError() << '\n';
    closesocket(rogue); client.shutdown(); host.shutdown();
    return 0;
}
