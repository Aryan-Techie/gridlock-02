// lab bench [words]: the speed test of the game (shared/bench.inc), played in the lab. How long things take here says nothing about it. But it has to get to every place, show the same there
// every time, leave out what it says it leaves out, and put everything back as it was.
namespace lab {
static void speedTest(const std::string &words) {
  static const int w = 1280, h = 720;
  bench.o = trial::Order();
  bench.o.read((words + ",quit").c_str());  // or it waits for somebody who has read the results
  bench.run(w, h, [] { return true; });
  front.quit = false;
}
// What the test has said: the lines of one kind, each as its words behind the name
struct Said {
  std::map<std::string, std::string> k;
  float operator[](const char *n) const {
    const auto i = k.find(n);
    return i == k.end() ? NAN : (float)atof(i->second.c_str());
  }
  std::string word(const char *n) const {
    const auto i = k.find(n);
    return i == k.end() ? "" : i->second;
  }
};
static std::vector<Said> said(const char *kind) {
  std::vector<Said> o;
  for (const std::string &l : trial::told) {
    if (l.compare(0, strlen(kind) + 1, std::string(kind) + " ")) continue;
    Said s;
    for (size_t a = l.find(' '); a != std::string::npos;) {
      const size_t e = l.find('=', a), b = l.find(' ', a + 1);
      if (e != std::string::npos && (b == std::string::npos || e < b)) s.k[l.substr(a + 1, e - a - 1)] = l.substr(e + 1, b == std::string::npos ? b : b - e - 1);
      a = b;
    }
    o.push_back(s);
  }
  return o;
}
}  // namespace lab
