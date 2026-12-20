// SPDX-License-Identifier: MPL-2.0
#include "../Bridge/ExternalAppLinkPolicy.h"
#include <cassert>
#include <cstdio>

static void TestAuthReturns() {
  auto components = [](NSString *url) { return [NSURLComponents componentsWithString:url]; };
  NSString *authorize = @"https://auth.eu.shadow.tech/hydra/oauth2/auth?client_id=desktop&response_type=code"
                         "&redirect_uri=tech.shadow%3A%2F%2Fopenidconnect%2Fcallback&state=a%2Bb%2Fc";
  NSURLComponents *source = components(@"https://auth.eu.shadow.tech/ui/hydra/consent");
  NSString *result = @"tech.shadow://openidconnect/callback?code=example&state=a%2Bb%2Fc";
  ExternalAuthReturn flow;
  assert(!flow.matches(source, result, 0));
  flow.observe(components(authorize), 10);
  assert(flow.matches(source, result, 11));
  assert(flow.matches(source, @"tech.shadow://openidconnect/callback?state=a%2Bb%2Fc&error=access_denied", 11));
  assert(!flow.matches(source, result, 910));
  for (NSString *other in @[@"https://auth.eu.shadow.tech.invalid/", @"http://auth.eu.shadow.tech/",
       @"https://auth.eu.shadow.tech:444/", @"https://user@auth.eu.shadow.tech/"]) {
    assert(!flow.matches(components(other), result, 12));
  }
  for (NSString *wrong in @[@"tech.shadow://openidconnect/other?code=example&state=a%2Bb%2Fc",
       @"tech.shadow://openidconnect/callback?code=example&state=a+b%2Fc",
       @"tech.shadow://openidconnect/callback?code=example", @"tech.shadow://openidconnect/callback?state=a%2Bb%2Fc",
       @"tech.shadow://openidconnect/callback?state=a%2Bb%2Fc&code=", [result stringByAppendingString:@"&state=wrong"],
       [result stringByAppendingString:@"&error=bad"], [result stringByAppendingString:@"#extra"],
       @"other://openidconnect/callback?code=example&state=a%2Bb%2Fc"]) {
    assert(!flow.matches(source, wrong, 12));
  }
  flow.observe(components(@"https://login.example.org/authorize?redirect_uri=https://auth.eu.shadow.tech/login"), 13);
  assert(!flow.matches(source, result, 14));
  flow.observe(source, 15);
  assert(flow.matches(source, result, 16));
  flow.observe(components(@"http://auth.eu.shadow.tech/"), 17);
  flow.observe(source, 18);
  assert(!flow.matches(source, result, 19));
  for (NSString *invalid in @[[authorize stringByAppendingString:@"&state=extra"],
       [authorize stringByAppendingString:@"&redirect_uri=other%3A%2Fcallback"],
       [authorize stringByReplacingOccurrencesOfString:@"https:" withString:@"http:"],
       [authorize stringByReplacingOccurrencesOfString:@"code" withString:@"token"],
       [authorize stringByReplacingOccurrencesOfString:@"tech.shadow" withString:@"file"]]) {
    ExternalAuthReturn rejected;
    rejected.observe(components(invalid), 20);
    assert(!rejected.callback);
  }
  puts("PASS: native OAuth redirects, issuer, expiration, federated login, exact route and unique state");
}

int main() {
  @autoreleasepool {
    TestAuthReturns();
    for (NSString *source in @[@"https://discord.gg/Test_Code-123",@"https://discord.com/invite/Test_Code-123",
         @"https://www.discord.com:443/invite/Test_Code-123?event=1",@"https://discord.com/invite-proxy/Test_Code-123"])
      assert([DiscordWebInviteCode([NSURLComponents componentsWithString:source]) isEqualToString:@"Test_Code-123"]);
    assert([DiscordWebInviteCode([NSURLComponents componentsWithString:@"https://discord.gg/gca"]) isEqualToString:@"gca"]);
    for (NSString *source in @[@"http://discord.com/invite/Test_Code-123",
         @"https://discord.com.example.org/invite/Test_Code-123",@"https://example.org/invite/Test_Code-123",
         @"https://discord.com@evil.example/invite/Test_Code-123",@"https://user@discord.com/invite/Test_Code-123",
         @"https://discord.com:444/invite/Test_Code-123",@"https://discord.com/channels/Test_Code-123",
         @"https://discord.com/invite/Test_Code-123/other",@"https://discord.com/invite/Test%2FCode",
         @"https://discord.gg/Test_Code-123/other",@"https://discord.com/invite/",@"file:///invite/gca",
         @"javascript:alert(1)",@"discord:///invite-proxy/gca"])
      assert(DiscordWebInviteCode([NSURLComponents componentsWithString:source]) == nil);
    puts("PASS: canonical Discord HTTPS invitations, exact codes, credentials, ports, lookalikes and unrelated routes");
  }
}
