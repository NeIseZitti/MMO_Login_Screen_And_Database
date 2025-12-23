#include <iostream>
#include <fstream>
#include <drogon/drogon.h>
#include <drogon/orm/DbClient.h>
#include <drogon/utils/Utilities.h>

using Req = const drogon::HttpRequestPtr &;
using Cb = std::function<void(const drogon::HttpResponsePtr &)> &&;

std::shared_ptr<drogon::orm::DbClient> dbClient;

// YARDIMCI FONKSİYON
drogon::HttpResponsePtr jsonResponse(bool success, const std::string& msg, 
                                     drogon::HttpStatusCode code = drogon::k200OK) {
    auto resp = drogon::HttpResponse::newHttpResponse();
    resp->setBody(R"({"success":)" + std::string(success ? "true" : "false") + 
                  R"(,"message":")" + msg + R"("})");
    resp->setContentTypeCode(drogon::CT_APPLICATION_JSON);
    resp->setStatusCode(code);
    return resp;
}

int main() {

    // postgresql baglantisi
    try {
        std::cout << "PostgreSQL'e baglaniliyor..." << std::endl;
        
        std::string connection_string = 
            "host=localhost "
            "port=5432 "
            "dbname=mmo_db "
            "user=postgres "
            "password=Miyav314159_";

        dbClient = drogon::orm::DbClient::newPgClient(connection_string, 1);
        
        auto result = dbClient->execSqlSync("SELECT 1");
        std::cout << "PostgreSQL'e baglanildi" << std::endl;

    } catch (const std::exception &e) {
        std::cerr << "PostgreSQL'e baglanilamadi " << e.what() << std::endl;
    }
    // baglanti sonu

    drogon::app().registerHandler("/img/megumin.png", [](Req req, Cb callback) {
        auto resp = drogon::HttpResponse::newFileResponse("../../views/megumin.png");
        callback(resp);
    });

    drogon::app().registerHandler("/", [](Req req, Cb callback) {
        auto resp = drogon::HttpResponse::newFileResponse("../../views/home.html");
        callback(resp);
    });
    
    // kayit
    drogon::app().registerHandler("/register",
        [](Req req, Cb callback) {
            if (req->getMethod() == drogon::Get) {
                callback(drogon::HttpResponse::newFileResponse("../../views/register.html"));
                return;
            }
            
            auto json = req->getJsonObject();
            if (!json) {
                callback(jsonResponse(false, "JSON yok"));
                return;
            }
            
            std::string u = (*json)["username"].asString();
            std::string e = (*json)["email"].asString();
            std::string p = (*json)["password"].asString();
            
            if (u.empty() || e.empty() || p.empty()) {
                callback(jsonResponse(false, "Eksik bilgi"));
                return;
            }
            
            if (!dbClient) {
                callback(jsonResponse(false, "DB baglantisi yok", drogon::k500InternalServerError));
                return;
            }
            
            std::string hash = drogon::utils::getSha256(p);
            
            dbClient->execSqlAsync(
                "INSERT INTO users (username, email, password_hash) VALUES ($1, $2, $3)",
                [callback](const drogon::orm::Result &r) {
                    callback(jsonResponse(true, "Kayit basarili!"));
                },
                [callback](const drogon::orm::DrogonDbException &e) {
                    std::string msg = "Kayit hatasi!";
                    if (std::string(e.base().what()).find("unique") != std::string::npos) {
                        msg = "Bu kullanici adi/email kullaniliyor!";
                    }
                    callback(jsonResponse(false, msg));
                },
                u, e, hash
            );
        },
        {drogon::Post, drogon::Get}
    );

    // Admin handler
    drogon::app().registerHandler("/admin", [](Req req, Cb callback) {
        auto resp = drogon::HttpResponse::newHttpResponse();
        
        std::ifstream file("../../views/admin.html");
        if(!file) {
            resp->setBody("admin.html not found!");
            callback(resp);
            return;
        }
        
        std::string html(
            (std::istreambuf_iterator<char>(file)),
            std::istreambuf_iterator<char>()
        );
        
        std::string jsData = "<script>const realUsers = [];</script>";
        
        if(dbClient) {
            try {
                auto result = dbClient->execSqlSync(
                    "SELECT id, username, email, created_at FROM users ORDER BY created_at DESC"
                );
                
                if(result.size() > 0) {
                    std::string usersArray = "[";
                    for(size_t i = 0; i < result.size(); ++i) {
                        const auto& row = result[i];
                        usersArray += "{";
                        usersArray += "id:" + std::to_string(row["id"].as<int>()) + ",";
                        usersArray += "name:'" + row["username"].as<std::string>() + "',";
                        usersArray += "email:'" + row["email"].as<std::string>() + "',";
                        usersArray += "date:'" + row["created_at"].as<std::string>().substr(0,10) + "'";
                        usersArray += "}";
                        if(i < result.size() - 1) usersArray += ",";
                    }
                    usersArray += "]";
                    jsData = "<script>const realUsers = " + usersArray + ";</script>";
                }
            } catch(...) {
                // Hata olursa bos dizi kalsin
            }
        }
        
        size_t pos = html.find("</body>");
        if(pos != std::string::npos) {
            html.insert(pos, jsData);
        } else {
            html += jsData;
        }
        
        resp->setBody(html);
        callback(resp);
    });
    
    // API HANDLER
    drogon::app().registerHandler("/api/admin/users/{id}",
        [](Req req, Cb callback, const std::string &idStr) {
            
            if (!dbClient) {
                callback(jsonResponse(false, "No database connection", drogon::k500InternalServerError));
                return;
            }

            try {
                int id = std::stoi(idStr);
                
                // DELETE
                if (req->getMethod() == drogon::HttpMethod::Delete) {
                    auto checkResult = dbClient->execSqlSync(
                        "SELECT username FROM users WHERE id = $1", id);
                    
                    if (checkResult.empty()) {
                        callback(jsonResponse(false, "User not found", drogon::k404NotFound));
                        return;
                    }
                    
                    std::string username = checkResult[0]["username"].as<std::string>();
                    dbClient->execSqlSync("DELETE FROM users WHERE id = $1", id);
                    
                    callback(jsonResponse(true, "User deleted"));
                    
                } 
                // PUT
                else if (req->getMethod() == drogon::HttpMethod::Put) {
                    auto json = req->getJsonObject();
                    if (!json) {
                        callback(jsonResponse(false, "No JSON data", drogon::k400BadRequest));
                        return;
                    }
                    
                    std::string username = (*json)["username"].asString();
                    std::string email = (*json)["email"].asString();
                    std::string password_hash;
                    
                    if (json->isMember("password") && !(*json)["password"].asString().empty()) {
                        password_hash = drogon::utils::getSha256((*json)["password"].asString());
                    }
                    
                    if (username.empty() || email.empty()) {
                        callback(jsonResponse(false, "Username and email required", drogon::k400BadRequest));
                        return;
                    }
                    
                    auto checkResult = dbClient->execSqlSync("SELECT id FROM users WHERE id = $1", id);
                    if (checkResult.empty()) {
                        callback(jsonResponse(false, "User not found", drogon::k404NotFound));
                        return;
                    }
                    
                    if (password_hash.empty()) {
                        dbClient->execSqlSync(
                            "UPDATE users SET username = $1, email = $2 WHERE id = $3",
                            username, email, id
                        );
                    } else {
                        dbClient->execSqlSync(
                            "UPDATE users SET username = $1, email = $2, password_hash = $3 WHERE id = $4",
                            username, email, password_hash, id
                        );
                    }
                    
                    callback(jsonResponse(true, "User updated"));
                    
                } else {
                    callback(jsonResponse(false, "Method not allowed", drogon::k405MethodNotAllowed));
                }
                
            } catch (const drogon::orm::DrogonDbException &e) {
                std::string error = e.base().what();
                std::string msg = "Database error";
                
                if (error.find("unique") != std::string::npos) {
                    msg = "Username or email already exists";
                }
                
                callback(jsonResponse(false, msg, drogon::k400BadRequest));
                
            } catch (...) {
                callback(jsonResponse(false, "Request error", drogon::k400BadRequest));
            }
        },
        {drogon::Delete, drogon::Put}
    );

    // SUNUCUYU BAŞLAT
    std::cout << "Sunucu baslatiliyor..." << std::endl;
    drogon::app().addListener("0.0.0.0", 8080);
    std::cout << "Sunucu baslatildi" << std::endl;
    drogon::app().run();
}
