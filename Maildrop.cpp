#include "Maildrop.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <set>
#include <stdexcept>

namespace fs = std::filesystem;

// Doc tep, doi moi dau xuong dong thanh CRLF va dam bao ket thuc bang CRLF.
static bool readNormalized(const std::string& path, std::string& out) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    std::string raw((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    out.clear();
    out.reserve(raw.size() + raw.size() / 40 + 2);
    for (size_t i = 0; i < raw.size(); ++i) {
        char c = raw[i];
        if (c == '\r') {
            out += "\r\n";
            if (i + 1 < raw.size() && raw[i + 1] == '\n') ++i;
        } else if (c == '\n') {
            out += "\r\n";
        } else {
            out += c;
        }
    }
    if (!out.empty() && out.compare(out.size() - 2, 2, "\r\n") != 0) out += "\r\n";
    return true;
}

static std::string makeUid(const std::string& stem) {
    std::string uid;
    for (size_t i = 0; i < stem.size() && uid.size() < 70; ++i) {
        unsigned char c = (unsigned char)stem[i];
        uid += (c >= 0x21 && c <= 0x7E) ? (char)c : '_';
    }
    if (uid.empty()) uid = "_";
    return uid;
}

Maildrop::Maildrop() {}

void Maildrop::load(const std::string& dir) {
    dir_ = dir;
    messages_.clear();

    std::vector<fs::path> files;
    std::error_code ec;
    for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
        if (!it->is_regular_file(ec)) continue;
        std::string ext = it->path().extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return (char)std::tolower(c); });
        if (ext == ".eml") files.push_back(it->path());
    }
    std::sort(files.begin(), files.end());

    std::set<std::string> used;
    for (size_t i = 0; i < files.size(); ++i) {
        std::string content;
        if (!readNormalized(files[i].string(), content)) continue;
        MailEntry e;
        e.index = (int)messages_.size() + 1;
        e.fileName = files[i].string();
        e.size = (long)content.size();
        e.uid = makeUid(files[i].stem().string());
        while (!used.insert(e.uid).second) e.uid = makeUid(e.uid.substr(0, 60) + "_" + std::to_string(e.index));
        messages_.push_back(e);
    }
}

int Maildrop::count() const {
    int n = 0;
    for (size_t i = 0; i < messages_.size(); ++i)
        if (!messages_[i].deleted) ++n;
    return n;
}

long Maildrop::totalSize() const {
    long s = 0;
    for (size_t i = 0; i < messages_.size(); ++i)
        if (!messages_[i].deleted) s += messages_[i].size;
    return s;
}

MailEntry* Maildrop::get(int n) {
    if (n < 1 || n > (int)messages_.size()) return nullptr;
    return &messages_[(size_t)n - 1];
}

std::string Maildrop::readContent(int n) {
    MailEntry* e = get(n);
    if (!e) throw std::runtime_error("no such message");
    std::string content;
    if (!readNormalized(e->fileName, content)) throw std::runtime_error("cannot read " + e->fileName);
    return content;
}

bool Maildrop::markDeleted(int n) {
    MailEntry* e = get(n);
    if (!e || e->deleted) return false;
    e->deleted = true;
    return true;
}

void Maildrop::resetDeleted() {
    for (size_t i = 0; i < messages_.size(); ++i) messages_[i].deleted = false;
}

bool Maildrop::commit() {
    bool ok = true;
    for (size_t i = 0; i < messages_.size(); ++i) {
        if (!messages_[i].deleted) continue;
        std::error_code ec;
        if (!fs::remove(messages_[i].fileName, ec) || ec) ok = false;
    }
    return ok;
}
