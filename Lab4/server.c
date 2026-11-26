#define _GNU_SOURCE
#include "server_common.h"

/*
 * Overbug Lab 4 starter server: the Lab 3 single-thread server with the
 * simulated work removed and a --players option added.
 *
 * One thread repeats three steps:
 *
 *   1. sleep until an input packet arrives or about 16 ms pass
 *   2. read every queued input packet, then update the game by the real time
 *      since the previous update
 *   3. build and send one OBST packet
 *
 * This is a sleep-loop server: how often the game updates depends on when
 * packets arrive and on poll() timeouts. Mission 2 replaces it with a
 * repeating 50 ms timer and fixed game steps.
 *
 *   ./server --players 2
 */

#define IDLE_WAIT_MS 16

int main(int argc, char **argv)
{
	struct config cfg = parse_args(argc, argv, "CPU");
	struct sockaddr_in display;
	int input = open_input_socket(&cfg);
	int output = open_output_socket(&cfg, &display);
	struct inputs inputs = {0};
	uint8_t last_mask[4] = {0};
	struct game game;
	uint64_t last_update_ns, tick_id = 0;

	install_signal_handlers();
	start_role(&cfg, 0, "server");
	init_game(&game);
	game.players_count = cfg.players;
	last_update_ns = monotonic_ns();

	while (!stop_requested) {
		wait_for_input(input, IDLE_WAIT_MS);
		receive_inputs(input, cfg.players, last_mask, &inputs);
		advance_game(&game, &inputs, &last_update_ns);
		++tick_id;
		send_obst_packet(output, &display, &game, tick_id);
	}

	close(input);
	close(output);
	return 0;
}
