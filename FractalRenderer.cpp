#include <SFML/Graphics.hpp>
#include <cmath>
#include <iostream>
#include <string>

#define SAVE_EVERY_FRAME

double width = 960;
double height = 540;
double maxIterations = 500;
double zoom = 100;
double zoomfactor = 1.1;

double centerX{-0.5f}, centerY(0.0f);
double offsetX{width / 2}, offsetY{height / 2};

struct complex
{
    double a, b;

    complex(double a, double b) : a{a}, b{b} {}
    complex() : a{0}, b{0} {}

    complex mul(const complex &z_) const
    {
        return complex(a * z_.a - b * z_.b, a * z_.b + b * z_.a);
    }

    complex operator+(const complex &z_) const
    {
        return complex(a + z_.a, b + z_.b);
    }

    double modsq()
    {
        return a * a + b * b;
    }
};

struct Palette
{
    struct ColorPoint
    {
        float value;
        sf::Vector3f rgb;
    };

    std::vector<ColorPoint> points;

    void addColorPoint(float value, sf::Color color)
    {
        points.push_back({value, {static_cast<float>(color.r), static_cast<float>(color.g), static_cast<float>(color.b)}});
    }

    sf::Vector3f getColorVec(float value)
    {
        if (value >= 1.0f)
        {
            return points.back().rgb;
        }
        else if (value <= 0.0f)
        {
            return points.front().rgb;
        }
        uint32_t i{0};
        for (const auto &cp : points)
        {
            if (cp.value > value)
            {
                const float range = cp.value - points[i - 1].value;
                const float pos = value - points[i - 1].value;
                const float ratio = pos / range;
                return (1.0f - ratio) * points[i - 1].rgb + ratio * cp.rgb;
            }
            ++i;
        }
        return {255.0f, 255.0f, 255.0f};
    }

    sf::Color getColor(float value)
    {
        return vec3ToColor(getColorVec(value));
    }

    static sf::Color vec3ToColor(sf::Vector3f v)
    {
        return {
            static_cast<uint8_t>(std::min(std::max(0.0f, v.x), 255.0f)),
            static_cast<uint8_t>(std::min(std::max(0.0f, v.y), 255.0f)),
            static_cast<uint8_t>(std::min(std::max(0.0f, v.z), 255.0f)),
        };
    }
};

// tweak this function to render different types of fractals
double generationFunction(double x, double y)
{
    double real, imag;
    real = (x - offsetX) / zoom + centerX;
    imag = (y - offsetY) / zoom + centerY;
    complex z, c;

    c.a = real;
    c.b = imag;

    int i = 0;
    while (i < maxIterations && z.modsq() < 4.f)
    {
        // z = complex(fabs(z.a), fabs(z.b));
        z = z.mul(z) + c;
        i++;
    }

    double zn = sqrt(z.modsq());
    return (double)i - log2(std::max(1.0, zn));
}


int main()
{
    // create a color palette
    Palette palette;
    palette.addColorPoint(0.0f, sf::Color{25, 24, 23});
    palette.addColorPoint(0.03f, sf::Color{120, 90, 70});
    palette.addColorPoint(0.05f, sf::Color{130, 24, 23});
    palette.addColorPoint(0.25f, sf::Color{250, 179, 100});
    palette.addColorPoint(0.5f, sf::Color{43, 65, 98});
    palette.addColorPoint(0.85f, sf::Color{11, 110, 79});
    palette.addColorPoint(0.95f, sf::Color{150, 110, 79});
    palette.addColorPoint(1.0f, sf::Color{0, 0, 0});

    bool needsUpdate{true};
    int imageIndex{0};
    sf::RenderWindow window(sf::VideoMode(width, height), "Fractal Renderer");
    window.setFramerateLimit(30);

    sf::Image image;
    image.create(width, height);
    sf::Texture texture;
    texture.create(width, height);
    sf::Sprite sprite(texture);

    // Main render loop
    while (window.isOpen())
    {
        sf::Event event;
        while (window.pollEvent(event))
        {
            if (event.type == sf::Event::Closed)
            {
                window.close();
            }

            if (event.type == sf::Event::MouseWheelScrolled)
            {
                double zoomCenterX = (event.mouseWheelScroll.x - width / 2.0f) / zoom + centerX;
                double zoomCenterY = (event.mouseWheelScroll.y - height / 2.0f) / zoom + centerY;
                if (event.mouseWheelScroll.delta > 0)
                {
                    zoom *= zoomfactor;
                }
                else
                {
                    zoom /= zoomfactor;
                }
                centerX = zoomCenterX - (event.mouseWheelScroll.x - width / 2.0f) / zoom;
                centerY = zoomCenterY - (event.mouseWheelScroll.y - height / 2.0f) / zoom;
                // maxIterations = std::min(1000.0, 50*log10(zoom) + 300.0);
                needsUpdate = true;
            }
        }

        if (needsUpdate)
        {
            for (int i = 0; i < width; i++)
            {
                for (int j = 0; j < height; j++)
                {
                    float iter = generationFunction(i, j);
                    sf::Color color = palette.getColor(iter / maxIterations);
                    image.setPixel(i, j, color);
                }
            }
            texture.update(image);
            std::cout << "Zoom: " << zoom << "x" << std::endl;

            #ifdef SAVE_EVERY_FRAME
                static int imageIndex{0};
                std::string filename = "renders/render" + std::to_string(imageIndex) + ".png";
                image.saveToFile(filename);
                imageIndex++;
            #endif

            needsUpdate = false;
        }

        window.clear();
        window.draw(sprite);
        window.display();
    }

    return 0;
}
