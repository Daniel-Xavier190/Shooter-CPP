#include <SDL2/SDL.h>
#include <iostream>
#include <vector>
#include <cmath>

const int LARGURA = 640;
const int ALTURA = 480;
const float GRAVIDADE = 0.5f;
const float PULO = -10.0f;
const float ACEL = 1.0f;
const float ATRITO = 0.85f;
const float VELOCIDADE_MAX = 6.0f;

struct Projetil {
    float x, y;
    float velX, velY;
    float raio;
};

struct Inimigo {
    SDL_Rect corpo;
    bool vivo;
};

std::vector<Inimigo> inimigos;
std::vector<SDL_Rect> blocos;
std::vector<Projetil> tiros;

void carregar_inimigos() {
    inimigos.push_back({{450, ALTURA - 82, 32, 32}, true});
    inimigos.push_back({{150, ALTURA - 82, 32, 32}, true});
}

void checarColisao(SDL_Rect& player, float& velX, float& velY, bool& noChao, const std::vector<SDL_Rect>& blocos) {
    player.x += (int)velX;
    for (auto& bloco : blocos) {
        if (SDL_HasIntersection(&player, &bloco)) {
            if (velX > 0)
                player.x = bloco.x - player.w;
            else if (velX < 0)
                player.x = bloco.x + bloco.w;
            velX = 0;
        }
    }

    player.y += (int)velY;
    noChao = false;
    for (auto& bloco : blocos) {
        if (SDL_HasIntersection(&player, &bloco)) {
            if (velY > 0) {
                player.y = bloco.y - player.h;
                velY = 0;
                noChao = true;
            } else if (velY < 0) {
                player.y = bloco.y + bloco.h;
                velY = 0;
            }
        }
    }
}

void desenhar_inimigo(SDL_Renderer* renderer) {
    SDL_SetRenderDrawColor(renderer, 200, 0, 0, 255);
    for (auto& i : inimigos) {
        if (i.vivo)
            SDL_RenderFillRect(renderer, &i.corpo);
    }
}

void atualizar_projetil() {
    for (size_t i = 0; i < tiros.size();) {
        tiros[i].x += tiros[i].velX;
        tiros[i].y += tiros[i].velY;

        SDL_Rect r = {(int)tiros[i].x, (int)tiros[i].y, (int)tiros[i].raio * 2, (int)tiros[i].raio * 2};
        bool remover = false;

        // Colisão com blocos
        for (auto& b : blocos) {
            if (SDL_HasIntersection(&r, &b)) {
                remover = true;
                break;
            }
        }

        // Colisão com inimigos
        for (auto& inimigo : inimigos) {
            if (inimigo.vivo && SDL_HasIntersection(&r, &inimigo.corpo)) {
                inimigo.vivo = false;
                remover = true;
                break;
            }
        }

        if (remover || tiros[i].x < 0 || tiros[i].x > LARGURA || tiros[i].y < 0 || tiros[i].y > ALTURA)
            tiros.erase(tiros.begin() + i);
        else
            ++i;
    }
}

void desenhar_projetil(SDL_Renderer* renderer) {
    SDL_SetRenderDrawColor(renderer, 255, 255, 0, 255);
    for (auto& t : tiros) {
        SDL_Rect r = {(int)t.x, (int)t.y, (int)t.raio * 2, (int)t.raio * 2};
        SDL_RenderFillRect(renderer, &r);
    }
}

void carregar_cenario() {
    blocos.push_back({0, ALTURA - 50, LARGURA, 50});
    blocos.push_back({200, ALTURA - 150, 100, 20});
    blocos.push_back({400, ALTURA - 50, 120, 20});
}

int main(int argc, char* argv[]) {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "Erro ao inicializar SDL: " << SDL_GetError() << std::endl;
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow(
        "SHooterKnight",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        640, 480,
        SDL_WINDOW_SHOWN
    );

    if (!window) {
        std::cerr << "Erro ao criar janela: " << SDL_GetError() << std::endl;
        SDL_Quit();
        return 1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!renderer) {
        std::cerr << "Erro ao criar renderizador: " << SDL_GetError() << std::endl;
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    bool rodando = true;
    SDL_Event evento;
    SDL_Rect player = {300, 380, 32, 32};
    float velX = 0.0f;
    float velY = 0.0f;
    bool noChao = true;

    carregar_cenario();
    carregar_inimigos();

    while (rodando) {
        while (SDL_PollEvent(&evento)) {
            if (evento.type == SDL_QUIT)
                rodando = false;

            if (evento.type == SDL_MOUSEBUTTONDOWN && evento.button.button == SDL_BUTTON_LEFT) {
                int mouseX, mouseY;
                SDL_GetMouseState(&mouseX, &mouseY);

                float dx = mouseX - (player.x + player.w / 2);
                float dy = mouseY - (player.y + player.h / 2);
                float dist = sqrt(dx * dx + dy * dy);
                if (dist == 0) dist = 1;

                float velTiro = 10.0f;
                Projetil p;
                p.x = player.x + player.w / 2;
                p.y = player.y + player.h / 2;
                p.velX = velTiro * (dx / dist);
                p.velY = velTiro * (dy / dist);
                p.raio = 4;
                tiros.push_back(p);
            }
        }

        SDL_PumpEvents();
        const Uint8* teclas = SDL_GetKeyboardState(NULL);

        if (teclas[SDL_SCANCODE_RIGHT]) velX += ACEL;
        if (teclas[SDL_SCANCODE_LEFT]) velX -= ACEL;

        if (velX > VELOCIDADE_MAX) velX = VELOCIDADE_MAX;
        if (velX < -VELOCIDADE_MAX) velX = -VELOCIDADE_MAX;

        velX *= ATRITO;

        if (teclas[SDL_SCANCODE_UP] && noChao) {
            velY = PULO;
            noChao = false;
        }

        velY += GRAVIDADE;
        checarColisao(player, velX, velY, noChao, blocos);
        atualizar_projetil();

        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);

        SDL_SetRenderDrawColor(renderer, 80, 80, 80, 255);
        for (auto& bloco : blocos)
            SDL_RenderFillRect(renderer, &bloco);

        SDL_SetRenderDrawColor(renderer, 255, 150, 0, 255);
        SDL_RenderFillRect(renderer, &player);

        desenhar_projetil(renderer);
        desenhar_inimigo(renderer);

        // Linha de mira
        int mouseX, mouseY;
        SDL_GetMouseState(&mouseX, &mouseY);
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 100);
        SDL_RenderDrawLine(renderer, player.x + player.w / 2, player.y + player.h / 2, mouseX, mouseY);

        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
