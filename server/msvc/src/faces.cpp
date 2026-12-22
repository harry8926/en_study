#include "server.h"
int matchFaces(const std::string&, const std::string&);
namespace ep {
static void compare(const string& reference, const string& photo) {
    int code = matchFaces(reference, photo);
    check(code != 1, "Face did not match. Retake the photo.", 403);
    check(code != 2, "Use a clear square portrait with exactly one face.");
    check(code == 0, "Face matching unavailable. Contact the teacher.", 503);
}
void enrollFace(DB& db, const string& uid, const J& photo) {
    if (missing(photo)) {
        db.query("DELETE FROM face_enrollments WHERE user_id=" + uid);
        return;
    }
    string jpeg = text(photo, 60000);
    compare(jpeg, "");
    db.query("INSERT INTO face_enrollments(user_id,photo) VALUES(" + uid + "," + sql(jpeg) +
             ") ON DUPLICATE KEY UPDATE photo=VALUES(photo)");
}
void Context::verifyFace(const string& aid, const string& token) {
    J row = db.one("SELECT e.photo FROM attempts a JOIN tests t ON t.id=a.test_id "
        "JOIN face_tests f ON f.test_id=t.id LEFT JOIN face_enrollments e ON e.user_id=a.user_id "
        "WHERE t.is_open=1 AND a.id=" + aid + " AND a.user_id=" + uid);
    check(!missing(row), "No such open face test.", 404);
    check(!missing(row.get("photo")), "Ask your teacher to enroll a photo.", 409);
    string ref = s(row.get("photo")), photo = text(body.get("photo"), 60000);
    check(ref != photo, "Take a new camera photo.", 403);
    compare(ref, photo);
    db.query("INSERT INTO face_passes(attempt_id,token_hash) VALUES(" + aid + "," + token +
             ") ON DUPLICATE KEY UPDATE token_hash=VALUES(token_hash)");
}
}
