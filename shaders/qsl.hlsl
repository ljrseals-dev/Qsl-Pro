// Bind g_QslLut with the 1024 (alpha, p_star) rows from tools/make_lut.
StructuredBuffer<float2> g_QslLut;

float QslBound(float delta, float r)
{
    float x = sqrt(saturate(1.0 - delta));
    if (x <= 0.0) return 0.0;
    float f = x * 1023.0;
    uint i = min((uint)f, 1022u);
    float2 s = lerp(g_QslLut[i], g_QslLut[i + 1], f - (float)i);
    r = max(r, 1e-5);
    if (r <= 1.0) return asin(x) / r;
    float p = 1.0 / (1.0 + r * r);
    if (p <= s.y) return s.x;
    return 2.0 * p * asin(min(x / sqrt(4.0 * p * (1.0 - p)), 1.0));
}
