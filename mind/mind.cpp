// The language model of the assistant. One line in is a question (\n and \\ written out), many lines out are the answer: t and a piece, then e.
// SIGUSR1 stops an answer. With --plain it answers one question as plain text and ends
#include "llama.h"
#include <algorithm>
#include <csignal>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <string>
#include <thread>
#include <unistd.h>
#include <vector>
#include <chrono>
#include <cstdlib>
static double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static volatile sig_atomic_t stop; static void on_stop(int) { stop = 1; }
static std::string open_(const std::string & s) { std::string o; for (size_t i = 0; i < s.size(); i++) if (s[i] == '\\' && i + 1 < s.size()) { i++; o += s[i] == 'n' ? '\n' : s[i]; } else o += s[i]; return o; }
static std::string shut(const std::string & s) { std::string o; for (char c : s) if (c == '\n') o += "\\n"; else if (c == '\\') o += "\\\\"; else if (c != '\r') o += c; return o; }
int main(int n, char ** a) {
	if (n < 2) return 2; double t0 = now(); bool stats = getenv("MIND_STATS"); bool plain = n > 2 && !strcmp(a[2], "--plain"); struct sigaction sa = {}; sa.sa_handler = on_stop; sa.sa_flags = SA_RESTART; sigaction(SIGUSR1, &sa, nullptr); llama_log_set([](ggml_log_level l, const char * t, void *) { if (l == GGML_LOG_LEVEL_ERROR) fputs(t, stderr); }, nullptr); llama_backend_init();
	llama_model_params mp = llama_model_default_params(); mp.n_gpu_layers = 0; llama_model * m = llama_model_load_from_file(a[1], mp); if (!m) { fputs("the model cannot be read\n", stderr); return 1; }
	const llama_vocab * v = llama_model_get_vocab(m); llama_context_params cp = llama_context_default_params(); int most = 4096; int k = llama_model_n_ctx_train(m); if (k > 0 && k < most) most = k; cp.n_ctx = most; cp.n_batch = 512; int cores = std::max(1u, std::thread::hardware_concurrency()), th = getenv("MIND_THREADS") ? std::max(1, atoi(getenv("MIND_THREADS"))) : cores < 3 ? cores : std::min(4, std::max(2, cores / 2)); cp.n_threads = th; cp.n_threads_batch = std::max(th, std::min(8, cores - 1)); /* writing gets slower with many, reading faster */ llama_context * c = llama_init_from_model(m, cp); if (!c) { fputs("there is not enough memory\n", stderr); return 1; }
	llama_sampler * s = llama_sampler_chain_init(llama_sampler_chain_default_params()); llama_sampler_chain_add(s, llama_sampler_init_penalties(llama_vocab_n_tokens(v), 256, 1.08f, 0, 0)); llama_sampler_chain_add(s, llama_sampler_init_top_k(30)); llama_sampler_chain_add(s, llama_sampler_init_top_p(.85f, 1)); llama_sampler_chain_add(s, llama_sampler_init_temp(.35f)); llama_sampler_chain_add(s, llama_sampler_init_dist(LLAMA_DEFAULT_SEED));
	std::vector<llama_token> had; std::string l; auto say = [&](const std::string & t) { if (plain) fputs(t.c_str(), stdout); else printf("t%s\n", shut(t).c_str()); fflush(stdout); };
	while (std::getline(std::cin, l)) {
		std::string q = open_(l); std::vector<llama_token> t(q.size() + 16); int z = llama_tokenize(v, q.data(), q.size(), t.data(), t.size(), true, true); if (z <= 0 || z > most - 700) { say("The question is too long."); if (!plain) { puts("e"); fflush(stdout); } continue; } t.resize(z); llama_sampler_reset(s);
		size_t same = 0; while (same < had.size() && same + 1 < t.size() && had[same] == t[same]) same++; llama_memory_seq_rm(llama_get_memory(c), 0, same, -1); had.resize(same); bool ok = true; // what was read before is not read again
		for (size_t i = same; i < t.size() && ok && !stop; i += 512) { int nn = std::min<size_t>(512, t.size() - i); ok = !llama_decode(c, llama_batch_get_one(t.data() + i, nn)); had.insert(had.end(), t.begin() + i, t.begin() + i + nn); }
		double t1 = now(); int made = 0; std::string half; for (int i = 0; ok && !stop && i < 640; i++) { llama_token x = llama_sampler_sample(s, c, -1); if (llama_vocab_is_eog(v, x)) break; char b[256]; int w = llama_token_to_piece(v, x, b, sizeof b, 0, false); if (w > 0) half.append(b, w);
			size_t cut = half.size(), back = 0; while (cut > 0 && back < 4 && (half[cut - 1] & 0xC0) == 0x80) { cut--; back++; } if (cut > 0 && (half[cut - 1] & 0x80)) { unsigned char f = half[cut - 1]; size_t need = f >= 0xF0 ? 3 : f >= 0xE0 ? 2 : 1; cut = back >= need ? half.size() : cut - 1; } else cut = half.size(); // whole letters only
			if (cut) { say(half.substr(0, cut)); half.erase(0, cut); } ok = !llama_decode(c, llama_batch_get_one(&x, 1)); had.push_back(x); made++; }
		if (stats) fprintf(stderr, "%d threads: %.1f s until the first word, %zu read, then %.1f words a second (%d)\n", th, t1 - t0, t.size(), made / (now() - t1), made);
		if (!ok) say("\n(It had to stop here.)"); if (plain) { puts(""); break; } puts("e"); fflush(stdout); stop = 0; }
	llama_sampler_free(s); llama_free(c); llama_model_free(m); return 0;
}
