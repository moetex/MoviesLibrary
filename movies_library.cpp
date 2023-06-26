#include <crow.h>
#include <crow/app.h>

#include <boost/uuid/random_generator.hpp>
#include <boost/uuid/uuid_io.hpp>
#include <boost/uuid/uuid.hpp>

#include <mongocxx/client.hpp>
#include <mongocxx/instance.hpp>
#include <bsoncxx/builder/stream/document.hpp>

#include <string>
#include <vector>
#include <optional>

struct Movie{
    std::string id, name;
};

[[nodiscard]] std::string generateId(){
    boost::uuids::random_generator generator;
    auto id_object = generator();
    return boost::uuids::to_string(id_object);
}

struct DatabaseManager{

    DatabaseManager(const mongocxx::client& client, const std::string& name) : 
        database(client["MoviesDatabase"]),
        database_name(name)
    {}

    [[nodiscard]] std::vector<Movie> getAll(){
        std::vector<Movie> movies;
        
        auto cursor = database[database_name].find({});
        for(auto doc : cursor){
            //if(doc["_id"])
            Movie movie{
                std::string(doc["_id"].get_string().value),
                std::string(doc["name"].get_string().value)
            };
            movies.emplace_back(movie);
        }
        return movies;
    }

    [[nodiscard]] Movie insert(const std::string& name){
        bsoncxx::builder::stream::document doc;
        auto id = generateId();
        doc << "_id"  << id
            << "name" << name;

        database[database_name].insert_one(doc.view());
        return {id, name};
    }

    [[nodiscard]] std::optional<Movie> findById(const std::string& id){

        bsoncxx::builder::stream::document doc;
        doc << "_id" << id;
    
        auto movie = database[database_name].find_one(doc.view());
        
        if(!movie) 
            return std::nullopt;

        return Movie{
            std::string(movie->view()["_id"].get_string().value),
            std::string(movie->view()["name"].get_string().value)
        };

    }

    [[nodiscard]] bool deleteById(const std::string& id){
        bsoncxx::builder::stream::document doc;
        doc << "_id" << id;

        auto result = database[database_name].delete_one(doc.view());
        return result && result->deleted_count() > 0 ? true : false;
    }

    void clear(){
        database[database_name].delete_many({});
    }

    [[nodiscard]] std::vector<Movie> findByName(const std::string& name){

        bsoncxx::builder::stream::document doc;
        doc << "name" << name;
    
        auto movies = database[database_name].find(doc.view());
        std::vector<Movie> found;
        for (auto doc : movies) {
            found.emplace_back(
                std::string(doc["_id"].get_string().value),
                std::string(doc["name"].get_string().value)
            );
        }
        return found;

    }

private:
    mongocxx::database database;
    std::string database_name;
};


struct Server{

    Server(const DatabaseManager& manager) : databaseManager(manager){
        setupEndpoints();
    }

    void setupEndpoints(){

        // Get all
        CROW_ROUTE(app, "/movies")
        ([this](){
            auto movies = databaseManager.getAll();

            crow::json::wvalue::list list;
            for(const auto& movie : movies){
                crow::json::wvalue movie_value;
                movie_value["id"] = movie.id;
                movie_value["name"] = movie.name;
                list.emplace_back(std::move(movie_value));
            }
            return crow::response(200, crow::json::wvalue(list));
        });


        // Insert
        CROW_ROUTE(app, "/movies").methods(crow::HTTPMethod::POST)
        ([this](const crow::request& request){

            auto requestBody = crow::json::load(request.body);

            if(!requestBody || !requestBody.has("name"))
                return crow::response(400, "Que miras bobo?");

            auto movie = databaseManager.insert(requestBody["name"].s());

            crow::json::wvalue response;
            response["id"] = movie.id;
            return crow::response(201, "\"" + movie.id + "\"");

        });

        // Find by ID
        CROW_ROUTE(app, "/movies/<string>")
        ([this](const std::string& id){
            auto movie = databaseManager.findById(id);
            if(!movie)
                return crow::response(404, "Not found");

            crow::json::wvalue value;
            value["id"] = movie->id;
            value["name"] = movie->name;
            return crow::response(200, value);

        });

        // Find by name
        CROW_ROUTE(app, "/movies/name/<string>")
        ([this](const std::string& name) {
            auto movies = databaseManager.findByName(name);
            crow::json::wvalue::list list;
            for (const auto& movie : movies) {
                crow::json::wvalue movie_value;
                movie_value["id"] = movie.id;
                movie_value["name"] = movie.name;
                list.emplace_back(std::move(movie_value));
            }
            return crow::json::wvalue(list);
        });

        // Delete by ID
        CROW_ROUTE(app, "/movies/id/<string>").methods(crow::HTTPMethod::DELETE)
        ([this](const std::string& id){
            return databaseManager.deleteById(id) ? crow::response(204) : crow::response(404);
        });

        // Delete all
        CROW_ROUTE(app, "/movies").methods(crow::HTTPMethod::DELETE)
        ([this]() {
            databaseManager.clear();
            return crow::response(204);
        });

    }

    void run(uint16_t port){
        app.port(port).run();
    }


private:
    DatabaseManager databaseManager;
    crow::SimpleApp app;
};

int main(){
    const auto DATABASE_URI = "mongodb://user:pass@database:27017";
    mongocxx::instance instance{};
    mongocxx::client client{mongocxx::uri{DATABASE_URI}};

    DatabaseManager databaseManager{client, "MoviesDatabase"};
    Server server{databaseManager};
    server.run(8080);

}



