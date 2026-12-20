// SPDX-License-Identifier: MPL-2.0
#import <Foundation/Foundation.h>

static NSString *ExternalAppScheme(NSString *address) {
  NSRange colon = [address rangeOfString:@":"];
  if (colon.location == NSNotFound || colon.location < 2 || colon.location > 128) return nil;
  NSString *scheme = [address substringToIndex:colon.location].lowercaseString;
  static NSSet<NSString *> *reserved = [NSSet setWithArray:@[
    @"http", @"https", @"about", @"blob", @"data", @"javascript", @"file", @"filesystem",
    @"chrome", @"devtools", @"view-source", @"ws", @"wss", @"ftp", @"urn",
    @"afp", @"applescript", @"disk", @"disks", @"hcp", @"ie.http", @"mk",
    @"ms-help", @"nntp", @"res", @"shell", @"vbscript", @"vnd.ms.radio",
    @"smb", @"nfs", @"sftp", @"ssh", @"telnet", @"vnc", @"jar", @"resource"
  ]];
  if ([reserved containsObject:scheme] || [scheme hasPrefix:@"chrome-"] || [scheme hasPrefix:@"local+"] ||
      [scheme hasPrefix:@"x-apple"] || [scheme hasPrefix:@"x-webkit"] || [scheme hasPrefix:@"webkit-"]) return nil;
  return scheme;
}

// OAuth query parameters use form encoding. Reject ambiguous values instead of
// choosing a different occurrence than the receiving app.
static NSDictionary<NSString *, NSString *> *AuthParameters(NSURLComponents *url) {
  NSURLComponents *query = [NSURLComponents new];
  query.percentEncodedQuery = [url.percentEncodedQuery stringByReplacingOccurrencesOfString:@"+" withString:@"%20"];
  NSMutableDictionary *values = [NSMutableDictionary dictionary];
  for (NSURLQueryItem *item in query.queryItems) {
    if (![@[@"client_id", @"response_type", @"redirect_uri", @"state", @"code", @"error"] containsObject:item.name]) continue;
    if (values[item.name] || !item.value.length) return nil;
    values[item.name] = item.value;
  }
  return values;
}

// Keep only the expected return of a native authorization-code flow, in memory
// on its own tab. A federated login can visit other HTTPS sites in between.
struct ExternalAuthReturn {
  NSString *host = nil;
  NSInteger port = 0;
  NSString *callback = nil;
  NSString *state = nil;
  NSTimeInterval expires = 0;
  bool lastHopIsIssuer = false;

  bool sameIssuer(NSURLComponents *web) const {
    return [web.scheme.lowercaseString isEqualToString:@"https"] && !web.user && !web.password &&
           [host isEqualToString:web.host.lowercaseString] && port == (web.port ? web.port.integerValue : 443);
  }

  void observe(NSURLComponents *web, NSTimeInterval now) {
    if (![web.scheme.lowercaseString isEqualToString:@"https"] || !web.host.length || web.user || web.password) {
      *this = {};
      return;
    }
    if (callback && now >= expires) *this = {};
    lastHopIsIssuer = sameIssuer(web);
    if (web.percentEncodedQuery.length > 32768 || ![web.percentEncodedQuery containsString:@"redirect_uri"]) return;
    NSDictionary *params = AuthParameters(web);
    NSString *target = params[@"redirect_uri"];
    if (!target.length || !ExternalAppScheme(target)) return;
    *this = {};
    if (![params[@"response_type"] isEqualToString:@"code"] || !params[@"client_id"] || !params[@"state"]) return;
    NSURLComponents *route = [NSURLComponents componentsWithString:target];
    if (!route.scheme || route.user || route.password || route.port || route.fragment || route.query ||
        (!route.host.length && ![route.percentEncodedPath hasPrefix:@"/"])) return;
    host = web.host.lowercaseString;
    port = web.port ? web.port.integerValue : 443;
    callback = route.string;
    state = params[@"state"];
    expires = now + 15 * 60;
    lastHopIsIssuer = true;
  }

  bool targetsCallback(NSString *address) const {
    return callback && [address hasPrefix:[callback stringByAppendingString:@"?"]];
  }

  bool matches(NSURLComponents *source, NSString *address, NSTimeInterval now) const {
    if (!targetsCallback(address) || now >= expires || !lastHopIsIssuer || !sameIssuer(source) ||
        address.length > 32768) return false;
    NSURLComponents *result = [NSURLComponents componentsWithString:address];
    if (!result || result.fragment) return false;
    NSDictionary *params = AuthParameters(result);
    bool hasCode = params[@"code"] != nil;
    bool hasError = params[@"error"] != nil;
    return [state isEqualToString:params[@"state"]] && hasCode != hasError;
  }
};

// Discord invitation offers are limited to canonical HTTPS invitation URLs.
// Other Discord routes and lookalike hosts remain ordinary web pages.
static NSString *DiscordWebInviteCode(NSURLComponents *url) {
  if (!url || url.user || url.password || (url.port && url.port.intValue != 443) ||
      ![url.scheme.lowercaseString isEqualToString:@"https"]) return nil;
  NSString *host = url.host.lowercaseString;
  NSMutableArray<NSString *> *path = [NSMutableArray array];
  for (NSString *part in [url.percentEncodedPath componentsSeparatedByString:@"/"]) if (part.length) [path addObject:part];
  NSString *code = nil;
  if ([@[@"discord.gg",@"www.discord.gg"] containsObject:host] && path.count == 1) code = path[0];
  if ([@[@"discord.com",@"www.discord.com"] containsObject:host] && path.count == 2 &&
      [@[@"invite",@"invite-proxy"] containsObject:path[0]]) code = path[1];
  NSCharacterSet *valid = [NSCharacterSet characterSetWithCharactersInString:@"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-"];
  return code.length && code.length <= 128 && [code rangeOfCharacterFromSet:valid.invertedSet].location == NSNotFound ? code : nil;
}
