# MMO Login Server Setup

## Turkce (ASCII -- Turkce harfsiz)

### Gereken Kurulumlar

-   Visual Studio 2022 (Community Edition)
-   git
-   cmake 3.16 veya ustu
-   PostgreSQL

PostgreSQL yuklendikten sonra cpp dosyasindaki Client ayarlarindan giris
bilgilerinizi duzenleyin.

### vcpkg Kurulumu

``` bash
cd C:\
git clone https://github.com/microsoft/vcpkg.git
cd vcpkg
.\bootstrap-vcpkg.bat
.\vcpkg integrate install
```

``` bash
.\vcpkg install drogon[postgresql] openssl jsoncpp zlib --triplet x64-windows
```

### Veritabani Ayarlari

pgAdmin uzerinden **mmo_db** adinda bir database olusturun ve asagidaki
sorguyu calistirin:

``` sql
CREATE TABLE users (
    id SERIAL PRIMARY KEY,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    username VARCHAR(50) UNIQUE NOT NULL,
    email VARCHAR(100) UNIQUE NOT NULL,
    password_hash VARCHAR(255) NOT NULL
);
```

### Derleme ve Calistirma

``` bash
cmake --build . --config Release
cd Release
start mmo_login.exe
```

Tarayicidan: http://localhost:8080/

------------------------------------------------------------------------

## English

### Requirements

-   Visual Studio 2022 (Community Edition)
-   git
-   cmake 3.16+
-   PostgreSQL

After installing PostgreSQL, update your credentials in the Client
settings inside the cpp file.

### vcpkg Setup

``` bash
cd C:\
git clone https://github.com/microsoft/vcpkg.git
cd vcpkg
.\bootstrap-vcpkg.bat
.\vcpkg integrate install
```

``` bash
.\vcpkg install drogon[postgresql] openssl jsoncpp zlib --triplet x64-windows
```

### Database Setup

Create a database named **mmo_db** and run:

``` sql
CREATE TABLE users (
    id SERIAL PRIMARY KEY,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    username VARCHAR(50) UNIQUE NOT NULL,
    email VARCHAR(100) UNIQUE NOT NULL,
    password_hash VARCHAR(255) NOT NULL
);
```

### Build and Run

``` bash
cmake --build . --config Release
cd Release
start mmo_login.exe
```

Open: http://localhost:8080/
