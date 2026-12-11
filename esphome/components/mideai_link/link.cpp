#include "link.h"

// Stubs: the interface the tests are written against (D-020). Each is implemented as its tests come up.

namespace esphome::mideai_link {

Link::Link(LinkListener *listener, const LinkConfig &config) : listener_(listener), config_(config) {}

void Link::configure(const LinkConfig &config) {}

void Link::start(uint32_t now) {}

void Link::receive(const uint8_t *data, size_t length, uint32_t now) {}

void Link::loop(uint32_t now) {}

bool Link::request(const Frame &frame, bool expects_answer) { return false; }

uint8_t Link::next_message_id() { return 0; }

void Link::set_network_status(const NetworkStatusCommand &status) {}

bool Link::started() const { return false; }

bool Link::busy() const { return false; }

}  // namespace esphome::mideai_link
