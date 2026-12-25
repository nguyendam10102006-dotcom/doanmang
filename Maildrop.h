// Maildrop.h - Hop thu cua mot nguoi dung (cac tep .eml trong 1 thu muc) + MailEntry
#ifndef MAILDROP_H
#define MAILDROP_H

#include <string>
#include <vector>

struct MailEntry {
    int index;             // so thu tu 1..n (co dinh trong phien, ke ca thu da danh dau xoa)
    std::string uid;       // id duy nhat (ten tep .eml, chi gom ky tu 0x21-0x7E, <= 70 ky tu)
    std::string fileName;  // duong dan tep .eml
    long size;             // so octet khi gui (da chuan hoa CRLF)
    bool deleted;          // danh dau xoa trong phien
    MailEntry() : index(0), size(0), deleted(false) {}
};

class Maildrop {
public:
    Maildrop();

    void load(const std::string& dir);          // nap danh sach tep .eml
    int count() const;                          // so thu chua danh dau xoa
    long totalSize() const;                     // tong dung luong thu chua danh dau xoa
    // Tra ve thu thu n (1..so thu), ke ca thu da danh dau xoa; nullptr neu n ngoai khoang.
    MailEntry* get(int n);
    // Doc noi dung thu n (CRLF, ket thuc bang CRLF). Nem std::runtime_error neu khong doc duoc.
    std::string readContent(int n);
    bool markDeleted(int n);                    // false neu khong ton tai / da danh dau
    void resetDeleted();
    bool commit();                              // xoa that cac tep da danh dau; false neu co tep xoa loi
    const std::vector<MailEntry>& entries() const { return messages_; }

private:
    std::string dir_;
    std::vector<MailEntry> messages_;
};

#endif
